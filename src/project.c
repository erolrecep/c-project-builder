/**
 * @file project.c
 * @brief Unified Project Scaffolding, Asset Copy, Library & Test Generation
 *
 * Uses one unified pipeline for single-template and multi-template creation,
 * supports RCRE vendored (isolated src/rcre_impl.c) & system modes, supports
 * RCRE test_framework.h (default) & Unity (--test=unity), and rolls back
 * partial directories on failure.
 */

#include "cpb.h"

#include <ctype.h>
#include <string.h>

static int validate_project_dependencies(const cpb_project_spec_t* spec) {
    cpb_config_t* cfg = get_global_config();
    if (cfg->skip_validation) {
        log_warning("Skipping dependency validation (skip_validation=true)");
        return 0;
    }

    for (int i = 0; i < spec->templates.count; i++) {
        const cpb_template_meta_t* m = cpb_get_template_meta(spec->templates.templates[i]);
        if (!m) continue;
        if (m->requires_openmp && !cpb_validate_openmp()) return 1;
        if (m->requires_mpi && !cpb_validate_mpi())       return 1;
        if (m->requires_sdl2 && !cpb_validate_sdl2())     return 1;
        if (m->requires_sdl3 && !cpb_validate_sdl3())     return 1;
        if (m->requires_cuda && !cpb_validate_cuda())     return 1;
    }

    cpb_rcre_profile_t prof = cpb_resolve_rcre_profile(spec);
    if (prof != CPB_RCRE_PROFILE_NONE && spec->rcre_mode == CPB_RCRE_MODE_SYSTEM) {
        char cf[256], ld[256];
        if (!cpb_probe_system_rcre(cf, sizeof(cf), ld, sizeof(ld))) {
            printf("Warning: System RCRE library (pkg-config rcre / librcre.a) not detected.\n");
            printf("         Build will look under RCRE_HOME or /usr/local. Configure via:\n");
            printf("         cpb config set rcre_prefix /path/to/rcre\n");
        } else {
            printf("✓ System RCRE library detected (%s)\n", ld);
        }
    }

    return 0;
}

static int install_test_framework(const char* project_path, cpb_test_fw_t fw) {
    RCRE_STRBUF_STACK(dest_dir, MAX_PATH_LEN);
    if (!rcre_strbuf_fmt(&dest_dir, "%s/test/test-framework", project_path) ||
        cpb_mkdir_p(rcre_strbuf_cstr(&dest_dir)) != 0) {
        return 1;
    }

    if (fw == CPB_TEST_RCRE) {
        char src[MAX_PATH_LEN];
        if (cpb_resolve_asset_path("test-frameworks/rcre/test_framework.h", src, sizeof(src)) != 0) {
            printf("Error: RCRE test_framework.h asset not found (check cpb_data_dir)\n");
            return 1;
        }
        RCRE_STRBUF_STACK(dst, MAX_PATH_LEN);
        if (!rcre_strbuf_fmt(&dst, "%s/test_framework.h", rcre_strbuf_cstr(&dest_dir))) return 1;
        return cpb_copy_file(src, rcre_strbuf_cstr(&dst));
    }

    const char* unity_files[] = {"unity.h", "unity.c", "unity_config.h", "unity_internals.h"};
    for (size_t i = 0; i < 4; i++) {
        RCRE_STRBUF_STACK(rel, MAX_PATH_LEN);
        if (!rcre_strbuf_fmt(&rel, "test-frameworks/unity/%s", unity_files[i])) return 1;
        char src[MAX_PATH_LEN];
        if (cpb_resolve_asset_path(rcre_strbuf_cstr(&rel), src, sizeof(src)) != 0) {
            printf("Error: Unity asset '%s' not found (check cpb_data_dir)\n", unity_files[i]);
            return 1;
        }
        RCRE_STRBUF_STACK(dst, MAX_PATH_LEN);
        if (!rcre_strbuf_fmt(&dst, "%s/%s", rcre_strbuf_cstr(&dest_dir), unity_files[i])) return 1;
        if (cpb_copy_file(src, rcre_strbuf_cstr(&dst)) != 0) return 1;
    }
    return 0;
}

static int install_rcre_assets(const char* project_path, const cpb_project_spec_t* spec) {
    cpb_rcre_profile_t prof = cpb_resolve_rcre_profile(spec);
    if (prof == CPB_RCRE_PROFILE_NONE) return 0;

    /* Copy AGPL-3.0 / Commercial license notice for transparency */
    char lic_src[MAX_PATH_LEN];
    if (cpb_resolve_asset_path("rcre/LICENSE.RCRE", lic_src, sizeof(lic_src)) == 0) {
        RCRE_STRBUF_STACK(lic_dst, MAX_PATH_LEN);
        if (rcre_strbuf_fmt(&lic_dst, "%s/LICENSE.RCRE", project_path)) {
            (void)cpb_copy_file(lic_src, rcre_strbuf_cstr(&lic_dst));
        }
    }

    if (spec->rcre_mode == CPB_RCRE_MODE_SYSTEM) {
        return 0; /* Headers & lib come from pkg-config / RCRE_HOME */
    }

    const char* hdr_name = cpb_rcre_profile_header_name(prof);
    if (!hdr_name) return 1;

    RCRE_STRBUF_STACK(rel, MAX_PATH_LEN);
    if (!rcre_strbuf_fmt(&rel, "rcre/%s", hdr_name)) return 1;

    char src[MAX_PATH_LEN];
    if (cpb_resolve_asset_path(rcre_strbuf_cstr(&rel), src, sizeof(src)) != 0) {
        printf("Error: RCRE header asset '%s' not found (check cpb_data_dir)\n", hdr_name);
        return 1;
    }

    RCRE_STRBUF_STACK(dst_hdr, MAX_PATH_LEN);
    if (!rcre_strbuf_fmt(&dst_hdr, "%s/include/rcre.h", project_path)) return 1;
    if (cpb_copy_file(src, rcre_strbuf_cstr(&dst_hdr)) != 0) return 1;

    /* Isolated single TU for RCRE implementation -> compiles once, <0.1s incremental edits */
    RCRE_STRBUF_STACK(impl_path, MAX_PATH_LEN);
    if (!rcre_strbuf_fmt(&impl_path, "%s/src/rcre_impl.c", project_path)) return 1;
    const char* impl_code =
        "/**\n"
        " * @file rcre_impl.c\n"
        " * @brief Dedicated RCRE implementation translation unit.\n"
        " *        Compiled once into build/rcre_impl.o so edits to src/main.c rebuild instantly.\n"
        " */\n\n"
        "#define RCRE_IMPLEMENTATION\n"
        "#include \"rcre.h\"\n";
    return cpb_write_cstr(rcre_strbuf_cstr(&impl_path), impl_code);
}

static int install_primary_main(const char* project_path, const cpb_project_spec_t* spec) {
    template_type_t primary = cpb_select_primary_template(&spec->templates);
    const cpb_template_meta_t* meta = cpb_get_template_meta(primary);
    if (!meta) return 1;

    char src[MAX_PATH_LEN];
    if (cpb_resolve_asset_path(meta->template_file, src, sizeof(src)) != 0) {
        printf("Error: Template source '%s' not found (check cpb_data_dir)\n", meta->template_file);
        return 1;
    }

    RCRE_STRBUF_STACK(dst, MAX_PATH_LEN);
    if (!rcre_strbuf_fmt(&dst, "%s/%s", project_path, meta->dest_main)) return 1;
    return cpb_copy_file(src, rcre_strbuf_cstr(&dst));
}

static int install_starter_test(const char* project_path, const cpb_project_spec_t* spec) {
    cpb_rcre_profile_t prof = cpb_resolve_rcre_profile(spec);
    bool uses_rcre = (prof != CPB_RCRE_PROFILE_NONE);

    RCRE_STRBUF_STACK(test_path, MAX_PATH_LEN);
    if (!rcre_strbuf_fmt(&test_path, "%s/test/test_smoke.c", project_path)) return 1;

    RCRE_Arena* arena = rcre_arena_create(16 * 1024);
    if (!arena) return 1;
    RCRE_StrBuilder sb = rcre_sb_init(arena, 4096);

    if (spec->test_fw == CPB_TEST_RCRE) {
        (void)rcre_sb_append_slice(&sb, RCRE_STR("#include \"test_framework.h\"\n"));
        if (uses_rcre) (void)rcre_sb_append_slice(&sb, RCRE_STR("#include \"rcre.h\"\n"));
        (void)rcre_sb_append_slice(&sb, RCRE_STR("\nstatic void test_smoke_basic(void) {\n"));
        if (uses_rcre) {
            (void)rcre_sb_append_slice(&sb, RCRE_STR(
                "    rcre_hal_init();\n"
                "    RCRE_Arena* arena = rcre_arena_create(64 * 1024);\n"
                "    ASSERT_NOT_NULL(arena);\n"
                "    size_t shape[2] = {4, 4};\n"
                "    RCRE_Tensor t = rcre_tensor_create(shape, 2, RCRE_DTYPE_F32, RCRE_LAYOUT_HWC, arena);\n"
                "    ASSERT_NOT_NULL(t.data);\n"
                "    ASSERT_UINT_EQ(16, t.numel);\n"
                "    rcre_arena_destroy(arena);\n"));
        } else {
            (void)rcre_sb_append_slice(&sb, RCRE_STR(
                "    ASSERT_INT_EQ(4, 2 + 2);\n"
                "    ASSERT_DOUBLE_NEAR(1.0, 0.5 + 0.5, 1e-12);\n"));
        }
        (void)rcre_sb_append_fmt(&sb,
            "}\n\n"
            "int main(void) {\n"
            "    test_suite_begin(\"%s Smoke Tests\");\n"
            "    TEST_RUN(test_smoke_basic);\n"
            "    return test_suite_report();\n"
            "}\n",
            spec->name);
    } else {
        (void)rcre_sb_append_slice(&sb, RCRE_STR("#include \"unity.h\"\n"));
        if (uses_rcre) (void)rcre_sb_append_slice(&sb, RCRE_STR("#include \"rcre.h\"\n"));
        (void)rcre_sb_append_slice(&sb, RCRE_STR(
            "\nvoid setUp(void) {}\n"
            "void tearDown(void) {}\n\n"
            "void test_smoke_basic(void) {\n"));
        if (uses_rcre) {
            (void)rcre_sb_append_slice(&sb, RCRE_STR(
                "    rcre_hal_init();\n"
                "    RCRE_Arena* arena = rcre_arena_create(64 * 1024);\n"
                "    TEST_ASSERT_NOT_NULL(arena);\n"
                "    rcre_arena_destroy(arena);\n"));
        } else {
            (void)rcre_sb_append_slice(&sb, RCRE_STR("    TEST_ASSERT_EQUAL_INT(4, 2 + 2);\n"));
        }
        (void)rcre_sb_append_slice(&sb, RCRE_STR(
            "}\n\n"
            "int main(void) {\n"
            "    UNITY_BEGIN();\n"
            "    RUN_TEST(test_smoke_basic);\n"
            "    return UNITY_END();\n"
            "}\n"));
    }

    int rc = cpb_write_file(rcre_strbuf_cstr(&test_path), rcre_sb_to_slice(&sb));
    rcre_arena_destroy(arena);
    return rc;
}

int generate_project_readme(const char* project_path, const cpb_project_spec_t* spec) {
    if (!project_path || !spec) return 1;

    RCRE_Arena* arena = rcre_arena_create(32 * 1024);
    if (!arena) return 1;

    RCRE_Slice tlist = template_set_to_slice(arena, &spec->templates);
    cpb_rcre_profile_t prof = cpb_resolve_rcre_profile(spec);
    bool uses_rcre = (prof != CPB_RCRE_PROFILE_NONE);

    RCRE_StrBuilder sb = rcre_sb_init(arena, 4096);
    (void)rcre_sb_append_fmt(&sb,
        "# %s\n\n"
        "Generated by **C Project Builder (CPB) v%s**.\n\n"
        "- **Templates:** `",
        spec->name, CPB_VERSION);
    (void)rcre_sb_append_slice(&sb, tlist);
    (void)rcre_sb_append_fmt(&sb,
        "`\n"
        "- **C Standard:** `%s`\n"
        "- **Test Framework:** `%s` (runs with AddressSanitizer & UBSan)\n",
        cpb_c_std_to_string(spec->c_std),
        cpb_test_fw_to_string(spec->test_fw));

    if (uses_rcre) {
        (void)rcre_sb_append_fmt(&sb,
            "- **RCRE Runtime:** `%s` (profile: `%s`)\n"
            "- **License Notice:** Uses RCRE (GNU AGPL-3.0 / Commercial — see `LICENSE.RCRE`).\n",
            cpb_rcre_mode_to_string(spec->rcre_mode),
            cpb_rcre_profile_to_string(prof));
    }

    (void)rcre_sb_append_slice(&sb, RCRE_STR("\n## Included Capabilities\n\n"));
    for (int i = 0; i < spec->templates.count; i++) {
        const cpb_template_meta_t* m = cpb_get_template_meta(spec->templates.templates[i]);
        if (m) {
            (void)rcre_sb_append_fmt(&sb, "- **%s**: %s\n", m->name, m->summary);
        }
    }

    (void)rcre_sb_append_slice(&sb, RCRE_STR(
        "\n## Quick Commands\n\n"
        "```bash\n"
        "make          # Build optimized application\n"
        "make run      # Build and run\n"
        "make test     # Build and run all tests under ASan + UBSan\n"
        "make clean    # Clean build directory\n"
        "```\n\n"
        "## Extending the Project\n\n"
        "```bash\n"
        "cpb add library my_module\n"
        "cpb add test-file test_my_module --for=my_module\n"
        "cpb update makefile\n"
        "make test\n"
        "```\n"));

    RCRE_STRBUF_STACK(path, MAX_PATH_LEN);
    int rc = 1;
    if (rcre_strbuf_fmt(&path, "%s/README.md", project_path)) {
        rc = cpb_write_file(rcre_strbuf_cstr(&path), rcre_sb_to_slice(&sb));
    }
    rcre_arena_destroy(arena);
    return rc;
}

int create_project_from_spec(const cpb_project_spec_t* spec) {
    if (!spec) return 1;

    if (!cpb_is_valid_project_name(spec->name)) {
        printf("Error: Invalid project name '%s' (use letters, digits, '_', '-', '.'; no slashes or '..')\n",
               spec->name);
        return 1;
    }

    if (validate_template_compatibility(&spec->templates, spec->c_std) != 0) {
        return 1;
    }

    RCRE_STRBUF_STACK(project_path, MAX_PATH_LEN);
    if (!rcre_strbuf_fmt(&project_path, "./%s", spec->name)) {
        printf("Error: Project path too long\n");
        return 1;
    }

    if (cpb_path_exists(rcre_strbuf_cstr(&project_path))) {
        log_error("Project path already exists: %s", rcre_strbuf_cstr(&project_path));
        printf("Error: Directory or file '%s' already exists\n", spec->name);
        return 1;
    }

    if (validate_project_dependencies(spec) != 0) {
        log_error("Dependency validation failed for project '%s'", spec->name);
        return 1;
    }

    log_info("Creating project '%s'", spec->name);

    const char* subdirs[] = {"src", "include", "test", "build"};
    if (cpb_mkdir_p(rcre_strbuf_cstr(&project_path)) != 0) {
        printf("Error: Failed to create directory '%s'\n", spec->name);
        return 1;
    }

    int rc = 0;
    for (size_t i = 0; i < 4 && rc == 0; i++) {
        RCRE_STRBUF_STACK(sub, MAX_PATH_LEN);
        if (!rcre_strbuf_fmt(&sub, "%s/%s", rcre_strbuf_cstr(&project_path), subdirs[i]) ||
            cpb_mkdir_p(rcre_strbuf_cstr(&sub)) != 0) {
            rc = 1;
        }
    }

    if (rc == 0) rc = cpb_write_manifest(rcre_strbuf_cstr(&project_path), spec);
    if (rc == 0) rc = generate_project_makefile(rcre_strbuf_cstr(&project_path), spec);
    if (rc == 0) rc = install_rcre_assets(rcre_strbuf_cstr(&project_path), spec);
    if (rc == 0) rc = install_primary_main(rcre_strbuf_cstr(&project_path), spec);
    if (rc == 0) rc = install_test_framework(rcre_strbuf_cstr(&project_path), spec->test_fw);
    if (rc == 0) rc = install_starter_test(rcre_strbuf_cstr(&project_path), spec);
    if (rc == 0) rc = generate_project_readme(rcre_strbuf_cstr(&project_path), spec);

    if (rc != 0) {
        log_error("Project creation failed for '%s'; rolling back directory", spec->name);
        (void)cpb_remove_tree(rcre_strbuf_cstr(&project_path));
        printf("Error: Failed to create project '%s' (rolled back)\n", spec->name);
        return 1;
    }

    cpb_rcre_profile_t prof = cpb_resolve_rcre_profile(spec);
    log_info("Project '%s' created successfully", spec->name);
    printf("✓ Project '%s' created successfully!\n", spec->name);
    printf("  C Standard:     %s\n", cpb_c_std_to_string(spec->c_std));
    printf("  Test Framework: %s\n", cpb_test_fw_to_string(spec->test_fw));
    if (prof != CPB_RCRE_PROFILE_NONE) {
        printf("  RCRE Engine:    %s (profile=%s)\n",
               cpb_rcre_mode_to_string(spec->rcre_mode),
               cpb_rcre_profile_to_string(prof));
    }
    printf("\nNext steps:\n");
    printf("  cd %s && make && make test\n", spec->name);
    return 0;
}

/* ========================================================================= */
/* Library & Test Scaffolding                                                */
/* ========================================================================= */

int add_library(const char* library_name) {
    if (!cpb_is_regular_file("Makefile") || !cpb_is_directory("src") || !cpb_is_directory("include")) {
        printf("Error: Not in a CPB project directory\n");
        return 1;
    }
    if (!cpb_is_valid_c_identifier(library_name)) {
        printf("Error: Library name '%s' must be a valid C identifier (e.g. math_utils)\n",
               library_name ? library_name : "");
        return 1;
    }

    RCRE_STRBUF_STACK(hdr_path, MAX_PATH_LEN);
    RCRE_STRBUF_STACK(src_path, MAX_PATH_LEN);
    if (!rcre_strbuf_fmt(&hdr_path, "include/%s.h", library_name) ||
        !rcre_strbuf_fmt(&src_path, "src/%s.c", library_name)) {
        return 1;
    }

    if (cpb_path_exists(rcre_strbuf_cstr(&hdr_path)) || cpb_path_exists(rcre_strbuf_cstr(&src_path))) {
        printf("Error: Library '%s' already exists\n", library_name);
        return 1;
    }

    RCRE_Arena* arena = rcre_arena_create(32 * 1024);
    if (!arena) return 1;

    RCRE_Slice upper = rcre_str_to_upper_ascii(arena, rcre_slice_from_cstr(library_name));

    RCRE_StrBuilder hdr = rcre_sb_init(arena, 2048);
    (void)rcre_sb_append_slice(&hdr, RCRE_STR("#ifndef "));
    (void)rcre_sb_append_slice(&hdr, upper);
    (void)rcre_sb_append_slice(&hdr, RCRE_STR("_H\n#define "));
    (void)rcre_sb_append_slice(&hdr, upper);
    (void)rcre_sb_append_fmt(&hdr,
        "_H\n\n"
        "#ifdef __cplusplus\n"
        "extern \"C\" {\n"
        "#endif\n\n"
        "int  %s_init(void);\n"
        "void %s_cleanup(void);\n"
        "int  %s_add(int a, int b);\n\n"
        "#ifdef __cplusplus\n"
        "}\n"
        "#endif\n\n"
        "#endif /* ",
        library_name, library_name, library_name);
    (void)rcre_sb_append_slice(&hdr, upper);
    (void)rcre_sb_append_slice(&hdr, RCRE_STR("_H */\n"));

    RCRE_StrBuilder src = rcre_sb_init(arena, 2048);
    (void)rcre_sb_append_fmt(&src,
        "#include \"%s.h\"\n\n"
        "static int g_%s_initialized = 0;\n\n"
        "int %s_init(void) {\n"
        "    g_%s_initialized = 1;\n"
        "    return 0;\n"
        "}\n\n"
        "void %s_cleanup(void) {\n"
        "    g_%s_initialized = 0;\n"
        "}\n\n"
        "int %s_add(int a, int b) {\n"
        "    if (!g_%s_initialized) (void)%s_init();\n"
        "    return a + b;\n"
        "}\n",
        library_name, library_name,
        library_name, library_name,
        library_name, library_name,
        library_name, library_name, library_name);

    int rc = 0;
    if (cpb_write_file(rcre_strbuf_cstr(&hdr_path), rcre_sb_to_slice(&hdr)) != 0 ||
        cpb_write_file(rcre_strbuf_cstr(&src_path), rcre_sb_to_slice(&src)) != 0) {
        rc = 1;
    }

    rcre_arena_destroy(arena);
    if (rc == 0) {
        printf("✓ Created library '%s':\n  - %s\n  - %s\n",
               library_name, rcre_strbuf_cstr(&hdr_path), rcre_strbuf_cstr(&src_path));
        printf("  Add tests: cpb add test-file test_%s --for=%s\n", library_name, library_name);
    }
    return rc;
}

int add_test_file(const char* test_name, const char* library_name, bool override_fw, cpb_test_fw_t fw) {
    if (!cpb_is_regular_file("Makefile") || !cpb_is_directory("src") || !cpb_is_directory("test")) {
        printf("Error: Not in a CPB project directory\n");
        return 1;
    }
    if (!cpb_is_valid_c_identifier(test_name)) {
        printf("Error: Test name '%s' must be a valid C identifier (e.g. test_math)\n",
               test_name ? test_name : "");
        return 1;
    }

    if (library_name) {
        if (!cpb_is_valid_c_identifier(library_name)) {
            printf("Error: Invalid library name '%s'\n", library_name);
            return 1;
        }
        RCRE_STRBUF_STACK(lh, MAX_PATH_LEN);
        RCRE_STRBUF_STACK(ls, MAX_PATH_LEN);
        if (!rcre_strbuf_fmt(&lh, "include/%s.h", library_name) ||
            !rcre_strbuf_fmt(&ls, "src/%s.c", library_name) ||
            !cpb_is_regular_file(rcre_strbuf_cstr(&lh)) ||
            !cpb_is_regular_file(rcre_strbuf_cstr(&ls))) {
            printf("Error: Library '%s' does not exist. Run: cpb add library %s\n",
                   library_name, library_name);
            return 1;
        }
    }

    /* Detect project's test framework from .cpb.ini unless overridden */
    cpb_test_fw_t effective_fw = fw;
    if (!override_fw) {
        cpb_project_spec_t manifest;
        if (cpb_read_manifest(".", &manifest) == 0) {
            effective_fw = manifest.test_fw;
        } else if (cpb_is_regular_file("test/test-framework/unity.h") &&
                   !cpb_is_regular_file("test/test-framework/test_framework.h")) {
            effective_fw = CPB_TEST_UNITY;
        } else {
            effective_fw = CPB_TEST_RCRE;
        }
    }

    RCRE_STRBUF_STACK(test_path, MAX_PATH_LEN);
    if (!rcre_strbuf_fmt(&test_path, "test/%s.c", test_name)) return 1;
    if (cpb_path_exists(rcre_strbuf_cstr(&test_path))) {
        printf("Error: Test file '%s' already exists\n", rcre_strbuf_cstr(&test_path));
        return 1;
    }

    RCRE_Arena* arena = rcre_arena_create(16 * 1024);
    if (!arena) return 1;
    RCRE_StrBuilder sb = rcre_sb_init(arena, 4096);

    if (effective_fw == CPB_TEST_RCRE) {
        (void)rcre_sb_append_slice(&sb, RCRE_STR("#include \"test_framework.h\"\n"));
        if (library_name) {
            (void)rcre_sb_append_fmt(&sb, "#include \"%s.h\"\n\n", library_name);
            (void)rcre_sb_append_fmt(&sb,
                "static void test_%s_lifecycle(void) {\n"
                "    ASSERT_INT_EQ(0, %s_init());\n"
                "    ASSERT_INT_EQ(7, %s_add(3, 4));\n"
                "    %s_cleanup();\n"
                "}\n\n"
                "int main(void) {\n"
                "    test_suite_begin(\"%s Tests\");\n"
                "    TEST_RUN(test_%s_lifecycle);\n"
                "    return test_suite_report();\n"
                "}\n",
                library_name, library_name, library_name, library_name,
                library_name, library_name);
        } else {
            (void)rcre_sb_append_fmt(&sb,
                "\nstatic void test_%s_basic(void) {\n"
                "    ASSERT_INT_EQ(1, 1);\n"
                "    ASSERT_DOUBLE_NEAR(3.0, 1.5 + 1.5, 1e-12);\n"
                "}\n\n"
                "int main(void) {\n"
                "    test_suite_begin(\"%s\");\n"
                "    TEST_RUN(test_%s_basic);\n"
                "    return test_suite_report();\n"
                "}\n",
                test_name, test_name, test_name);
        }
    } else {
        (void)rcre_sb_append_slice(&sb, RCRE_STR("#include \"unity.h\"\n"));
        if (library_name) {
            (void)rcre_sb_append_fmt(&sb, "#include \"%s.h\"\n\n", library_name);
            (void)rcre_sb_append_fmt(&sb,
                "void setUp(void) { (void)%s_init(); }\n"
                "void tearDown(void) { %s_cleanup(); }\n\n"
                "void test_%s_add(void) {\n"
                "    TEST_ASSERT_EQUAL_INT(7, %s_add(3, 4));\n"
                "}\n\n"
                "int main(void) {\n"
                "    UNITY_BEGIN();\n"
                "    RUN_TEST(test_%s_add);\n"
                "    return UNITY_END();\n"
                "}\n",
                library_name, library_name, library_name, library_name, library_name);
        } else {
            (void)rcre_sb_append_fmt(&sb,
                "\nvoid setUp(void) {}\n"
                "void tearDown(void) {}\n\n"
                "void test_%s_basic(void) {\n"
                "    TEST_ASSERT_EQUAL_INT(1, 1);\n"
                "}\n\n"
                "int main(void) {\n"
                "    UNITY_BEGIN();\n"
                "    RUN_TEST(test_%s_basic);\n"
                "    return UNITY_END();\n"
                "}\n",
                test_name, test_name);
        }
    }

    int rc = cpb_write_file(rcre_strbuf_cstr(&test_path), rcre_sb_to_slice(&sb));
    rcre_arena_destroy(arena);
    if (rc == 0) {
        printf("✓ Created %s test file: %s\n",
               cpb_test_fw_to_string(effective_fw), rcre_strbuf_cstr(&test_path));
        printf("  Run tests: make test\n");
    }
    return rc;
}
