#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "cpb.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        print_help();
        return 1;
    }

    // Parse command
    if (strcmp(argv[1], "create") == 0) {
        return handle_create_command(argc, argv);
    } else if (strcmp(argv[1], "add") == 0) {
        return handle_add_command(argc, argv);
    } else if (strcmp(argv[1], "run") == 0) {
        return handle_run_command(argc, argv);
    } else if (strcmp(argv[1], "clean") == 0) {
        return handle_clean_command(argc, argv);
    } else if (strcmp(argv[1], "update") == 0) {
        return handle_update_command(argc, argv);
    } else if (strcmp(argv[1], "config") == 0) {
        return handle_config_command(argc, argv);
    } else if (strcmp(argv[1], "help") == 0 || strcmp(argv[1], "--help") == 0) {
        print_help();
        return 0;
    } else {
        printf("Unknown command: %s\n", argv[1]);
        print_help();
        return 1;
    }
}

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
    printf("Examples:\n");
    printf("  cpb create MyProject --template=basic\n");
    printf("  cpb create GraphicsApp --template=sdl2,image-processing\n");
    printf("  cpb create ParallelApp --templates=openmp,mpi\n");
    printf("  cpb create VisionApp --template=computer-vision,data-science\n");
    printf("  cpb add library utils\n");
    printf("  cpb add test-file matrix_test\n");
    printf("  cpb add test-file utils_test --for=utils\n");
}
