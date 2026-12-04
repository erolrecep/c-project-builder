/**
 * @file commands.c
 * @brief CLI Command Parsers & Dispatchers (RCRE-backed, zero system() calls)
 */

#include "cpb.h"

void print_templates_catalog(void) {
    printf("Available CPB v%s Templates:\n\n", CPB_VERSION);
    printf("  %-18s %-10s %s\n", "Template", "RCRE", "Description");
    printf("  %-18s %-10s %s\n", "------------------", "----------", "------------------------------------------------------------");
    for (int i = 0; i < TEMPLATE_COUNT; i++) {
        const cpb_template_meta_t* m = cpb_get_template_meta((template_type_t)i);
        if (!m) continue;
        printf("  %-18s %-10s %s\n",
               m->name,
               m->uses_rcre ? cpb_rcre_profile_to_string(m->min_profile) : "none",
               m->summary);
    }
    printf("\nCombine templates with commas: cpb create App --template=data-science,image-processing\n");
}

int handle_create_command(int argc, char* argv[]) {
    if (argc < 3) {
        printf("Error: Project name is required\n");
        printf("Usage: cpb create <project_name> [--template=<t1>[,<t2>...]]\n");
        printf("                  [--rcre=vendored|system] [--profile=core|cv|ds|full]\n");
        printf("                  [--test=rcre|unity] [--std=c23|c99]\n");
        return 1;
    }

    cpb_config_t* cfg = get_global_config();
    cpb_project_spec_t spec = {0};
    if (!rcre_cstr_copy_bounded(spec.name, sizeof(spec.name), rcre_slice_from_cstr(argv[2]))) {
        printf("Error: Project name too long\n");
        return 1;
    }
    spec.rcre_mode = cfg->default_rcre_mode;
    spec.rcre_profile = CPB_RCRE_PROFILE_NONE;
    spec.profile_explicit = false;
    spec.test_fw = cfg->default_test_fw;
    spec.c_std = CPB_STD_C23;

    bool template_specified = false;

    for (int i = 3; i < argc; i++) {
        RCRE_Slice arg = rcre_slice_from_cstr(argv[i]);
        bool stripped = false;
        RCRE_Slice val = {0};

        val = rcre_slice_strip_prefix(arg, RCRE_STR("--template="), &stripped);
        if (stripped) {
            RCRE_STRBUF_STACK(vbuf, 512);
            if (!rcre_strbuf_copy(&vbuf, val) || parse_template_list(rcre_strbuf_cstr(&vbuf), &spec.templates) != 0) {
                return 1;
            }
            template_specified = true;
            continue;
        }

        val = rcre_slice_strip_prefix(arg, RCRE_STR("--templates="), &stripped);
        if (stripped) {
            RCRE_STRBUF_STACK(vbuf, 512);
            if (!rcre_strbuf_copy(&vbuf, val) || parse_template_list(rcre_strbuf_cstr(&vbuf), &spec.templates) != 0) {
                return 1;
            }
            template_specified = true;
            continue;
        }

        val = rcre_slice_strip_prefix(arg, RCRE_STR("--rcre="), &stripped);
        if (stripped) {
            if (rcre_slice_eq(val, RCRE_STR("vendored"))) {
                spec.rcre_mode = CPB_RCRE_MODE_VENDORED;
            } else if (rcre_slice_eq(val, RCRE_STR("system"))) {
                spec.rcre_mode = CPB_RCRE_MODE_SYSTEM;
            } else {
                printf("Error: Invalid --rcre value (expected 'vendored' or 'system')\n");
                return 1;
            }
            continue;
        }

        val = rcre_slice_strip_prefix(arg, RCRE_STR("--profile="), &stripped);
        if (stripped) {
            RCRE_STRBUF_STACK(vbuf, 32);
            if (!rcre_strbuf_copy(&vbuf, val)) return 1;
            cpb_rcre_profile_t p = cpb_parse_rcre_profile(rcre_strbuf_cstr(&vbuf));
            if (p == CPB_RCRE_PROFILE_NONE) {
                printf("Error: Invalid --profile value (expected core, cv, ds, or full)\n");
                return 1;
            }
            spec.rcre_profile = p;
            spec.profile_explicit = true;
            continue;
        }

        val = rcre_slice_strip_prefix(arg, RCRE_STR("--test="), &stripped);
        if (stripped) {
            if (rcre_slice_eq(val, RCRE_STR("rcre"))) {
                spec.test_fw = CPB_TEST_RCRE;
            } else if (rcre_slice_eq(val, RCRE_STR("unity"))) {
                spec.test_fw = CPB_TEST_UNITY;
            } else {
                printf("Error: Invalid --test value (expected 'rcre' or 'unity')\n");
                return 1;
            }
            continue;
        }

        val = rcre_slice_strip_prefix(arg, RCRE_STR("--std="), &stripped);
        if (stripped) {
            if (rcre_slice_eq(val, RCRE_STR("c23")) || rcre_slice_eq(val, RCRE_STR("c2x"))) {
                spec.c_std = CPB_STD_C23;
            } else if (rcre_slice_eq(val, RCRE_STR("c99"))) {
                spec.c_std = CPB_STD_C99;
            } else {
                printf("Error: Invalid --std value (expected 'c23' or 'c99')\n");
                return 1;
            }
            continue;
        }

        printf("Error: Unknown option '%s'\n", argv[i]);
        return 1;
    }

    if (!template_specified) {
        spec.templates.templates[0] = TEMPLATE_BASIC;
        spec.templates.count = 1;
    }

    return create_project_from_spec(&spec);
}

int handle_add_command(int argc, char* argv[]) {
    if (argc < 3) {
        printf("Error: Add command requires a subcommand\n");
        printf("Usage:\n");
        printf("  cpb add library <library_name>\n");
        printf("  cpb add test-file <test_name> [--for=<library_name>] [--test=rcre|unity]\n");
        return 1;
    }

    RCRE_Slice sub = rcre_slice_from_cstr(argv[2]);

    if (rcre_slice_eq(sub, RCRE_STR("library"))) {
        if (argc < 4) {
            printf("Error: Library name is required\n");
            return 1;
        }
        return add_library(argv[3]);
    }

    if (rcre_slice_eq(sub, RCRE_STR("test-file"))) {
        if (argc < 4) {
            printf("Error: Test name is required\n");
            return 1;
        }
        const char* test_name = argv[3];
        RCRE_STRBUF_STACK(lib_buf, MAX_NAME_LEN);
        bool has_lib = false;
        bool override_fw = false;
        cpb_test_fw_t fw = CPB_TEST_RCRE;

        for (int i = 4; i < argc; i++) {
            RCRE_Slice arg = rcre_slice_from_cstr(argv[i]);
            bool stripped = false;
            RCRE_Slice val = rcre_slice_strip_prefix(arg, RCRE_STR("--for="), &stripped);
            if (stripped && val.len > 0) {
                if (!rcre_strbuf_copy(&lib_buf, val)) {
                    printf("Error: Library name too long\n");
                    return 1;
                }
                has_lib = true;
                continue;
            }
            val = rcre_slice_strip_prefix(arg, RCRE_STR("--test="), &stripped);
            if (stripped) {
                override_fw = true;
                if (rcre_slice_eq(val, RCRE_STR("unity"))) {
                    fw = CPB_TEST_UNITY;
                } else if (rcre_slice_eq(val, RCRE_STR("rcre"))) {
                    fw = CPB_TEST_RCRE;
                } else {
                    printf("Error: Invalid --test value (expected 'rcre' or 'unity')\n");
                    return 1;
                }
                continue;
            }
            printf("Error: Unknown option '%s'\n", argv[i]);
            return 1;
        }
        return add_test_file(test_name, has_lib ? rcre_strbuf_cstr(&lib_buf) : nullptr, override_fw, fw);
    }

    printf("Error: Unknown add subcommand '%s' (expected 'library' or 'test-file')\n", argv[2]);
    return 1;
}

int handle_run_command(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    return run_project();
}

int handle_clean_command(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    return clean_project();
}

int handle_update_command(int argc, char* argv[]) {
    if (argc < 3 || !rcre_slice_eq(rcre_slice_from_cstr(argv[2]), RCRE_STR("makefile"))) {
        printf("Usage: cpb update makefile\n");
        return 1;
    }
    return update_makefile();
}

static void print_log_tail(const char* path, size_t max_lines) {
    RCRE_Arena* arena = rcre_arena_create(512 * 1024);
    if (!arena) return;

    RCRE_Slice content = {0};
    if (cpb_read_file(arena, path, &content) != 0 || content.len == 0) {
        printf("No log entries found.\n");
        rcre_arena_destroy(arena);
        return;
    }

    /* Count total newlines and print last max_lines cleanly without shell */
    size_t lines_found = 0;
    size_t start = content.len;
    while (start > 0) {
        start--;
        if (content.data[start] == '\n') {
            if (start + 1 < content.len) {
                lines_found++;
                if (lines_found >= max_lines) {
                    start++;
                    break;
                }
            }
        }
    }

    RCRE_Slice tail = rcre_slice_sub(content, start, content.len);
    printf(RCRE_STR_FMT, RCRE_STR_ARG(tail));
    rcre_arena_destroy(arena);
}

int handle_config_command(int argc, char* argv[]) {
    if (argc < 3) {
        printf("Usage: cpb config <show|init|set|get|path|log>\n");
        return 1;
    }

    RCRE_Slice sub = rcre_slice_from_cstr(argv[2]);
    cpb_config_t* cfg = get_global_config();

    if (rcre_slice_eq(sub, RCRE_STR("show"))) {
        printf("CPB v%s Configuration:\n\n", CPB_VERSION);
        printf("[General]\n");
        printf("  min_gcc_version   = %d\n", cfg->min_gcc_version);
        printf("  verbose_output    = %s\n", cfg->verbose_output ? "true" : "false");
        printf("  skip_validation   = %s\n", cfg->skip_validation ? "true" : "false");
        printf("  default_rcre_mode = %s\n", cpb_rcre_mode_to_string(cfg->default_rcre_mode));
        printf("  default_test_fw   = %s\n\n", cpb_test_fw_to_string(cfg->default_test_fw));
        printf("[Tools]\n");
        printf("  gnuplot_path      = %s\n", cfg->gnuplot_path);
        printf("  pkg_config_path   = %s\n\n", cfg->pkg_config_path);
        printf("[Directories]\n");
        printf("  cpb_data_dir      = %s\n", cfg->cpb_data_dir);
        printf("  rcre_prefix       = %s\n", cfg->rcre_prefix[0] ? cfg->rcre_prefix : "(auto / pkg-config)");
        printf("  user_config_dir   = %s\n", cfg->user_config_dir);
        return 0;
    }

    if (rcre_slice_eq(sub, RCRE_STR("init"))) {
        (void)init_default_config(cfg);
        if (save_config(cfg) != 0) {
            printf("Error: Failed to save default configuration\n");
            return 1;
        }
        printf("✓ Default configuration saved to %s\n", get_config_file_path());
        return 0;
    }

    if (rcre_slice_eq(sub, RCRE_STR("path"))) {
        printf("Configuration file: %s\n", get_config_file_path());
        printf("Configuration dir:  %s\n", get_config_dir_path());
        printf("Log file:           %s\n", get_log_file_path());
        return 0;
    }

    if (rcre_slice_eq(sub, RCRE_STR("log"))) {
        const char* log_file = get_log_file_path();
        printf("Recent log entries (%s):\n\n", log_file);
        print_log_tail(log_file, 20);
        return 0;
    }

    if (rcre_slice_eq(sub, RCRE_STR("set"))) {
        if (argc < 5) {
            printf("Usage: cpb config set <key> <value>\n");
            return 1;
        }
        RCRE_Slice key = rcre_slice_from_cstr(argv[3]);
        RCRE_Slice val = rcre_slice_from_cstr(argv[4]);

        if (rcre_slice_eq(key, RCRE_STR("min_gcc_version"))) {
            int64_t v = 0;
            if (!rcre_slice_parse_i64(val, &v) || v < 1 || v > 99) {
                printf("Error: min_gcc_version must be an integer between 1 and 99\n");
                return 1;
            }
            cfg->min_gcc_version = (int)v;
        } else if (rcre_slice_eq(key, RCRE_STR("verbose_output"))) {
            bool b = false;
            if (!rcre_slice_parse_bool(val, &b)) {
                printf("Error: verbose_output expects true/false or 1/0\n");
                return 1;
            }
            cfg->verbose_output = b;
        } else if (rcre_slice_eq(key, RCRE_STR("skip_validation"))) {
            bool b = false;
            if (!rcre_slice_parse_bool(val, &b)) {
                printf("Error: skip_validation expects true/false or 1/0\n");
                return 1;
            }
            cfg->skip_validation = b;
        } else if (rcre_slice_eq(key, RCRE_STR("default_rcre_mode"))) {
            if (rcre_slice_eq(val, RCRE_STR("system"))) {
                cfg->default_rcre_mode = CPB_RCRE_MODE_SYSTEM;
            } else if (rcre_slice_eq(val, RCRE_STR("vendored"))) {
                cfg->default_rcre_mode = CPB_RCRE_MODE_VENDORED;
            } else {
                printf("Error: default_rcre_mode expects 'vendored' or 'system'\n");
                return 1;
            }
        } else if (rcre_slice_eq(key, RCRE_STR("default_test_fw"))) {
            if (rcre_slice_eq(val, RCRE_STR("unity"))) {
                cfg->default_test_fw = CPB_TEST_UNITY;
            } else if (rcre_slice_eq(val, RCRE_STR("rcre"))) {
                cfg->default_test_fw = CPB_TEST_RCRE;
            } else {
                printf("Error: default_test_fw expects 'rcre' or 'unity'\n");
                return 1;
            }
        } else if (rcre_slice_eq(key, RCRE_STR("gnuplot_path"))) {
            (void)rcre_cstr_copy_bounded(cfg->gnuplot_path, sizeof(cfg->gnuplot_path), val);
        } else if (rcre_slice_eq(key, RCRE_STR("pkg_config_path"))) {
            (void)rcre_cstr_copy_bounded(cfg->pkg_config_path, sizeof(cfg->pkg_config_path), val);
        } else if (rcre_slice_eq(key, RCRE_STR("cpb_data_dir"))) {
            (void)rcre_cstr_copy_bounded(cfg->cpb_data_dir, sizeof(cfg->cpb_data_dir), val);
        } else if (rcre_slice_eq(key, RCRE_STR("rcre_prefix"))) {
            (void)rcre_cstr_copy_bounded(cfg->rcre_prefix, sizeof(cfg->rcre_prefix), val);
        } else {
            printf("Error: Unknown configuration key '%s'\n", argv[3]);
            return 1;
        }

        if (save_config(cfg) != 0) {
            printf("Error: Failed to write configuration\n");
            return 1;
        }
        printf("✓ Updated %s = %s\n", argv[3], argv[4]);
        return 0;
    }

    if (rcre_slice_eq(sub, RCRE_STR("get"))) {
        if (argc < 4) {
            printf("Usage: cpb config get <key>\n");
            return 1;
        }
        RCRE_Slice key = rcre_slice_from_cstr(argv[3]);
        if (rcre_slice_eq(key, RCRE_STR("min_gcc_version"))) {
            printf("%d\n", cfg->min_gcc_version);
        } else if (rcre_slice_eq(key, RCRE_STR("verbose_output"))) {
            printf("%s\n", cfg->verbose_output ? "true" : "false");
        } else if (rcre_slice_eq(key, RCRE_STR("skip_validation"))) {
            printf("%s\n", cfg->skip_validation ? "true" : "false");
        } else if (rcre_slice_eq(key, RCRE_STR("default_rcre_mode"))) {
            printf("%s\n", cpb_rcre_mode_to_string(cfg->default_rcre_mode));
        } else if (rcre_slice_eq(key, RCRE_STR("default_test_fw"))) {
            printf("%s\n", cpb_test_fw_to_string(cfg->default_test_fw));
        } else if (rcre_slice_eq(key, RCRE_STR("gnuplot_path"))) {
            printf("%s\n", cfg->gnuplot_path);
        } else if (rcre_slice_eq(key, RCRE_STR("pkg_config_path"))) {
            printf("%s\n", cfg->pkg_config_path);
        } else if (rcre_slice_eq(key, RCRE_STR("cpb_data_dir"))) {
            printf("%s\n", cfg->cpb_data_dir);
        } else if (rcre_slice_eq(key, RCRE_STR("rcre_prefix"))) {
            printf("%s\n", cfg->rcre_prefix);
        } else {
            printf("Error: Unknown configuration key '%s'\n", argv[3]);
            return 1;
        }
        return 0;
    }

    printf("Error: Unknown config subcommand '%s'\n", argv[2]);
    return 1;
}
