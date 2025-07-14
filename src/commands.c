#include "cpb.h"

int handle_create_command(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Error: Project name is required\n");
        printf("Usage: cpb create <project_name> --template=<template>[,<template2>,...]\n");
        printf("       cpb create <project_name> --templates=<template1>,<template2>,...\n");
        return 1;
    }

    char *project_name = argv[2];
    template_set_t template_set = {0};
    int use_multi_template = 0;

    // Parse template options
    for (int i = 3; i < argc; i++) {
        if (strncmp(argv[i], "--template=", 11) == 0) {
            // Check if it contains commas (multiple templates)
            char *template_str = argv[i] + 11;
            if (strchr(template_str, ',')) {
                // Multiple templates
                if (parse_template_list(template_str, &template_set) != 0) {
                    return 1;
                }
                use_multi_template = 1;
            } else {
                // Single template (backward compatibility)
                template_type_t template = parse_template(template_str);
                if (template == TEMPLATE_UNKNOWN) {
                    printf("Error: Unknown template '%s'\n", template_str);
                    return 1;
                }
                template_set.templates[0] = template;
                template_set.count = 1;
                use_multi_template = 1;
            }
        } else if (strncmp(argv[i], "--templates=", 12) == 0) {
            // Alternative syntax for multiple templates
            if (parse_template_list(argv[i] + 12, &template_set) != 0) {
                return 1;
            }
            use_multi_template = 1;
        }
    }

    // Default to basic template if none specified
    if (!use_multi_template) {
        template_set.templates[0] = TEMPLATE_BASIC;
        template_set.count = 1;
    }

    // Validate template compatibility
    if (validate_template_compatibility(&template_set) != 0) {
        return 1;
    }

    char *template_str = template_set_to_string(&template_set);
    printf("Creating project '%s' with template(s): %s...\n",
           project_name, template_str ? template_str : "basic");

    int result;
    if (template_set.count == 1) {
        // Use single template function for backward compatibility
        result = create_project(project_name, template_set.templates[0]);
    } else {
        // Use multi-template function
        result = create_project_multi(project_name, &template_set);
    }

    if (template_str) free(template_str);
    return result;
}

int handle_add_command(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Error: Add command requires a subcommand\n");
        printf("Usage: \n");
        printf("  cpb add library <library_name>\n");
        printf("  cpb add test-file <test_name>\n");
        printf("  cpb add test-file <test_name> --for=<library_name>\n");
        return 1;
    }

    char *subcommand = argv[2];

    if (strcmp(subcommand, "library") == 0) {
        if (argc < 4) {
            printf("Error: Library name is required\n");
            printf("Usage: cpb add library <library_name>\n");
            return 1;
        }
        return add_library(argv[3]);
    }
    else if (strcmp(subcommand, "test-file") == 0) {
        if (argc < 4) {
            printf("Error: Test name is required\n");
            printf("Usage: cpb add test-file <test_name> [--for=<library_name>]\n");
            return 1;
        }

        char *test_name = argv[3];
        char *library_name = NULL;

        // Check for --for=<library_name> option
        for (int i = 4; i < argc; i++) {
            if (strncmp(argv[i], "--for=", 6) == 0) {
                library_name = argv[i] + 6;
                break;
            }
        }

        if (library_name) {
            return add_test_file_for_library(test_name, library_name);
        } else {
            return add_test_file(test_name);
        }
    }
    else {
        printf("Error: Unknown add subcommand '%s'\n", subcommand);
        printf("Available subcommands: library, test-file\n");
        return 1;
    }
}

int handle_run_command(int argc, char *argv[]) {
    (void)argc; // Suppress unused parameter warning
    (void)argv;
    
    return run_project();
}

int handle_clean_command(int argc, char *argv[]) {
    (void)argc; // Suppress unused parameter warning
    (void)argv;
    
    return clean_project();
}

int handle_update_command(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Error: Update command requires a subcommand\n");
        printf("Usage: cpb update <makefile>\n");
        return 1;
    }

    char *subcommand = argv[2];
    
    if (strcmp(subcommand, "makefile") == 0) {
        return update_makefile();
    } else {
        printf("Error: Unknown update subcommand '%s'\n", subcommand);
        printf("Available subcommands: makefile\n");
        return 1;
    }
}

int handle_config_command(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Usage: cpb config <subcommand>\n");
        printf("Subcommands:\n");
        printf("  show                    Show current configuration\n");
        printf("  init                    Initialize default configuration\n");
        printf("  set <key> <value>       Set a configuration value\n");
        printf("  get <key>               Get a configuration value\n");
        printf("  path                    Show configuration file path\n");
        printf("  log                     Show recent log entries\n");
        return 1;
    }

    char *subcommand = argv[2];
    cpb_config_t* config = get_global_config();

    if (strcmp(subcommand, "show") == 0) {
        printf("CPB Configuration:\n\n");
        printf("[General]\n");
        printf("  min_gcc_version = %d\n", config->min_gcc_version);
        printf("  verbose_output = %s\n", config->verbose_output ? "true" : "false");
        printf("  skip_validation = %s\n", config->skip_validation ? "true" : "false");
        printf("\n[Tools]\n");
        printf("  gnuplot_path = %s\n", config->gnuplot_path);
        printf("  pkg_config_path = %s\n", config->pkg_config_path);
        printf("\n[Directories]\n");
        printf("  cpb_data_dir = %s\n", config->cpb_data_dir);
        printf("  user_config_dir = %s\n", config->user_config_dir);
        printf("\n[GCC Paths]\n");
        for (int i = 0; i < config->gcc_paths_count; i++) {
            printf("  gcc_path[%d] = %s\n", i, config->gcc_paths[i]);
        }
        printf("\n[MPI Paths]\n");
        for (int i = 0; i < config->mpi_paths_count; i++) {
            printf("  mpi_path[%d] = %s\n", i, config->mpi_paths[i]);
        }
        return 0;
    }

    if (strcmp(subcommand, "init") == 0) {
        printf("Initializing default configuration...\n");
        init_default_config(config);
        if (save_config(config) == 0) {
            printf("Default configuration saved successfully.\n");
        }
        return 0;
    }

    if (strcmp(subcommand, "path") == 0) {
        printf("Configuration file: %s\n", get_config_file_path());
        printf("Configuration directory: %s\n", get_config_dir_path());
        printf("Log file: %s\n", get_log_file_path());
        return 0;
    }

    if (strcmp(subcommand, "log") == 0) {
        char* log_file = get_log_file_path();
        printf("Recent log entries from: %s\n\n", log_file);

        // Show last 20 lines of the log file
        char cmd[MAX_PATH_LEN + 20];
        snprintf(cmd, sizeof(cmd), "tail -20 '%s' 2>/dev/null || echo 'No log entries found'", log_file);
        system(cmd);
        return 0;
    }

    if (strcmp(subcommand, "set") == 0) {
        if (argc < 5) {
            printf("Usage: cpb config set <key> <value>\n");
            return 1;
        }

        char *key = argv[3];
        char *value = argv[4];

        if (strcmp(key, "min_gcc_version") == 0) {
            config->min_gcc_version = atoi(value);
        } else if (strcmp(key, "verbose_output") == 0) {
            config->verbose_output = (strcmp(value, "true") == 0 || strcmp(value, "1") == 0);
        } else if (strcmp(key, "skip_validation") == 0) {
            config->skip_validation = (strcmp(value, "true") == 0 || strcmp(value, "1") == 0);
        } else if (strcmp(key, "gnuplot_path") == 0) {
            strncpy(config->gnuplot_path, value, MAX_CONFIG_VALUE_LEN - 1);
        } else if (strcmp(key, "pkg_config_path") == 0) {
            strncpy(config->pkg_config_path, value, MAX_CONFIG_VALUE_LEN - 1);
        } else if (strcmp(key, "cpb_data_dir") == 0) {
            strncpy(config->cpb_data_dir, value, MAX_CONFIG_VALUE_LEN - 1);
        } else {
            printf("Unknown configuration key: %s\n", key);
            return 1;
        }

        if (save_config(config) == 0) {
            printf("Configuration updated: %s = %s\n", key, value);
        }
        return 0;
    }

    if (strcmp(subcommand, "get") == 0) {
        if (argc < 4) {
            printf("Usage: cpb config get <key>\n");
            return 1;
        }

        char *key = argv[3];

        if (strcmp(key, "min_gcc_version") == 0) {
            printf("%d\n", config->min_gcc_version);
        } else if (strcmp(key, "verbose_output") == 0) {
            printf("%s\n", config->verbose_output ? "true" : "false");
        } else if (strcmp(key, "skip_validation") == 0) {
            printf("%s\n", config->skip_validation ? "true" : "false");
        } else if (strcmp(key, "gnuplot_path") == 0) {
            printf("%s\n", config->gnuplot_path);
        } else if (strcmp(key, "pkg_config_path") == 0) {
            printf("%s\n", config->pkg_config_path);
        } else if (strcmp(key, "cpb_data_dir") == 0) {
            printf("%s\n", config->cpb_data_dir);
        } else {
            printf("Unknown configuration key: %s\n", key);
            return 1;
        }
        return 0;
    }

    printf("Unknown config subcommand: %s\n", subcommand);
    return 1;
}
