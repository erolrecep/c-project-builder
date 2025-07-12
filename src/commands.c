#include "cpb.h"

int handle_create_command(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Error: Project name is required\n");
        printf("Usage: cpb create <project_name> --template=<template>\n");
        return 1;
    }

    char *project_name = argv[2];
    template_type_t template = TEMPLATE_BASIC; // default

    // Parse template option
    for (int i = 3; i < argc; i++) {
        if (strncmp(argv[i], "--template=", 11) == 0) {
            template = parse_template(argv[i] + 11);
            if (template == TEMPLATE_UNKNOWN) {
                printf("Error: Unknown template '%s'\n", argv[i] + 11);
                return 1;
            }
        }
    }

    printf("Creating project '%s' with template '%s'...\n", 
           project_name, template_to_string(template));

    return create_project(project_name, template);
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
