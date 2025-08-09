/**
 * @file main.c
 * @brief C Project Builder (CPB) - Main entry point
 * @author CPB Development Team
 * @version 1.0
 * @date 2025
 *
 * This file contains the main entry point for the C Project Builder (CPB)
 * command-line tool. It handles command parsing, logging initialization,
 * and dispatches commands to appropriate handlers.
 *
 * CPB is a comprehensive framework for creating and managing C projects
 * with professional structure, multiple template support, and intelligent
 * build system generation.
 *
 * Usage: cpb <command> [options]
 *
 * Available commands:
 * - create: Create new C projects with various templates
 * - add: Add libraries or test files to existing projects
 * - run: Build and run projects
 * - clean: Clean build artifacts
 * - update: Update project files (Makefiles, etc.)
 * - config: Manage configuration settings
 * - help: Show help information
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "cpb.h"

/**
 * @brief Main entry point for the CPB application
 * @param argc Number of command line arguments
 * @param argv Array of command line argument strings
 * @return Exit code: 0 for success, non-zero for error
 *
 * This function initializes the logging system, parses command line arguments,
 * and dispatches to the appropriate command handler. It also handles logging
 * cleanup and ensures proper exit codes are returned.
 *
 * The function logs all arguments for debugging purposes and provides
 * comprehensive error handling for unknown commands.
 */
int main(int argc, char *argv[]) {
    // Initialize logging system for debugging and error tracking
    init_logging();

    // Log startup information for debugging
    log_info("CPB started with %d arguments", argc);
    for (int i = 0; i < argc; i++) {
        log_debug("argv[%d] = %s", i, argv[i]);
    }

    // Validate minimum argument count
    if (argc < 2) {
        log_warning("No command provided, showing help");
        print_help();
        cleanup_logging();
        return 1;
    }

    // Parse command
    log_info("Processing command: %s", argv[1]);

    int result = 0;
    if (strcmp(argv[1], "create") == 0) {
        result = handle_create_command(argc, argv);
    } else if (strcmp(argv[1], "add") == 0) {
        result = handle_add_command(argc, argv);
    } else if (strcmp(argv[1], "run") == 0) {
        result = handle_run_command(argc, argv);
    } else if (strcmp(argv[1], "clean") == 0) {
        result = handle_clean_command(argc, argv);
    } else if (strcmp(argv[1], "update") == 0) {
        result = handle_update_command(argc, argv);
    } else if (strcmp(argv[1], "config") == 0) {
        result = handle_config_command(argc, argv);
    } else if (strcmp(argv[1], "help") == 0 || strcmp(argv[1], "--help") == 0) {
        log_info("Showing help");
        print_help();
        result = 0;
    } else {
        log_error("Unknown command: %s", argv[1]);
        printf("Unknown command: %s\n", argv[1]);
        print_help();
        result = 1;
    }

    log_info("Command completed with exit code: %d", result);
    cleanup_logging();
    return result;
}

/**
 * @brief Display comprehensive help information
 *
 * This function prints detailed usage information including:
 * - Available commands and their descriptions
 * - Supported project templates with explanations
 * - Template compatibility information
 * - Practical examples for common use cases
 *
 * The help is designed to be comprehensive yet readable, providing
 * both quick reference and detailed guidance for new users.
 */
void print_help() {
    printf("C Project Builder (CPB) - A framework for creating C projects\n\n");
    printf("Usage: cpb <command> [options]\n\n");
    printf("Commands:\n");
    printf("  create <project_name> --template=<template>     Create a new C project\n");
    printf("  create <project_name> --template=<t1>,<t2>,...  Create with multiple templates\n");
    printf("  create <project_name> --templates=<t1>,<t2>,... Alternative multi-template syntax\n");
    printf("  add library <library_name>                      Add a new library\n");
    printf("  add test-file <test_name>                       Add a general test file\n");
    printf("  add test-file <test_name> --for=<library_name>  Add a test file for a specific library\n");
    printf("  run                                              Run the project\n");
    printf("  clean                                            Clean build files\n");
    printf("  update makefile                                  Update the Makefile\n");
    printf("  help                                             Show this help message\n\n");
    printf("Available templates:\n");
    printf("  basic            - Basic C project\n");
    printf("  openmp           - OpenMP parallel computing\n");
    printf("  mpi              - MPI message passing\n");
    printf("  image-processing - Image processing with STB library\n");
    printf("  computer-vision  - Computer vision project\n");
    printf("  sdl2             - SDL2 graphics project\n");
    printf("  sdl3             - SDL3 graphics project (next-gen SDL)\n");
    printf("  cuda             - CUDA GPU computing\n");
    printf("  hpc              - High Performance Computing (OpenMP + MPI + CUDA)\n");
    printf("  data-science     - Data science (CSV + gnuplot + GSL)\n\n");
    printf("Template Compatibility:\n");
    printf("  • SDL2 and SDL3 cannot be used together\n");
    printf("  • HPC template includes OpenMP, MPI, and CUDA (redundant templates ignored)\n");
    printf("  • Most other templates can be combined\n\n");
    printf("Multi-template Demo Behavior:\n");
    printf("  • The initial demo comes from a single primary template\n");
    printf("  • Primary selection: hpc > (openmp+mpi) > first listed template\n");
    printf("  • Extra templates add flags/libs and may add Makefile targets (e.g., data-science adds 'demo'/'plot')\n\n");
    printf("Examples:\n");
    printf("  cpb create MyProject --template=basic\n");
    printf("  cpb create GraphicsApp --template=sdl2,image-processing\n");
    printf("  cpb create ParallelApp --templates=openmp,mpi\n");
    printf("  cpb create VisionApp --template=computer-vision,data-science\n");
    printf("  cpb add library utils\n");
    printf("  cpb add test-file matrix_test\n");
    printf("  cpb add test-file utils_test --for=utils\n");
}
