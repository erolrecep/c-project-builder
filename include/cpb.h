#ifndef CPB_H
#define CPB_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdbool.h>

// Maximum path length
#define MAX_PATH_LEN 1024
#define MAX_NAME_LEN 256

// Template types
typedef enum {
    TEMPLATE_BASIC,
    TEMPLATE_OPENMP,
    TEMPLATE_MPI,
    TEMPLATE_IMAGE_PROCESSING,
    TEMPLATE_COMPUTER_VISION,
    TEMPLATE_SDL2,
    TEMPLATE_SDL3,
    TEMPLATE_CUDA,
    TEMPLATE_HPC,
    TEMPLATE_DATA_SCIENCE,
    TEMPLATE_UNKNOWN
} template_type_t;

// Project structure
typedef struct {
    char name[MAX_NAME_LEN];
    char path[MAX_PATH_LEN];
    template_type_t template;
} project_t;

// Function declarations
void print_help(void);
int handle_create_command(int argc, char *argv[]);
int handle_add_command(int argc, char *argv[]);
int handle_run_command(int argc, char *argv[]);
int handle_clean_command(int argc, char *argv[]);
int handle_update_command(int argc, char *argv[]);

// Project creation functions
int create_project(const char *project_name, template_type_t template);
int create_directory_structure(const char *project_path);
int generate_makefile(const char *project_path, template_type_t template);
int generate_enhanced_makefile(const char *project_name, bool has_libraries, bool has_tests, bool has_unity);
int generate_main_file(const char *project_path, template_type_t template);
int generate_readme(const char *project_path, const char *project_name, template_type_t template);
int copy_test_framework(const char *project_path);
int copy_image_processing_files(const char *project_path);

// Template functions
template_type_t parse_template(const char *template_str);
const char* template_to_string(template_type_t template);

// Utility functions
int create_directory(const char *path);
int file_exists(const char *path);
int write_file(const char *path, const char *content);
char* read_file(const char *path);

// Compiler detection functions
int check_gcc_version(char *compiler_path, size_t path_size);
int validate_openmp_compiler(void);
int check_mpi_compiler(char *compiler_path, size_t path_size);
int validate_mpi_compiler(void);
int validate_sdl2_installation(void);
int validate_sdl3_installation(void);

// Add functionality
int add_test_file(const char *test_name);
int add_test_file_for_library(const char *test_name, const char *library_name);
int add_library(const char *library_name);

// Project management
int run_project(void);
int clean_project(void);
int update_makefile(void);

#endif // CPB_H
