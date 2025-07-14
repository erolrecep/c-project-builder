/**
 * @file cpb.h
 * @brief C Project Builder (CPB) - Main header file
 * @author CPB Development Team
 * @version 1.0
 * @date 2025
 *
 * This header file contains all the core definitions, structures, and function
 * declarations for the C Project Builder framework. CPB is a comprehensive
 * tool for creating, managing, and building different types of C projects
 * with professional structure and best practices.
 *
 * Key Features:
 * - Multiple project templates (basic, OpenMP, MPI, SDL2/3, CUDA, HPC, etc.)
 * - Multi-template support for combining features
 * - Intelligent Makefile generation
 * - Configuration management system
 * - Comprehensive logging system
 * - Library and test file management
 * - Cross-platform compiler detection
 */

#ifndef CPB_H
#define CPB_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdbool.h>

/**
 * @defgroup Constants System Constants
 * @brief Core system constants and limits
 * @{
 */

/** @brief Maximum length for file and directory paths */
#define MAX_PATH_LEN 1024

/** @brief Maximum length for project and library names */
#define MAX_NAME_LEN 256

/** @brief Maximum number of templates that can be combined in multi-template projects */
#define MAX_TEMPLATES 10

/** @brief Maximum number of paths that can be configured for each tool/library */
#define MAX_CONFIG_PATHS 10

/** @brief Maximum length for configuration values */
#define MAX_CONFIG_VALUE_LEN 512

/** @} */ // end of Constants group

/**
 * @defgroup Templates Project Templates
 * @brief Available project templates and template management
 * @{
 */

/**
 * @brief Enumeration of available project templates
 *
 * Each template provides a specific project configuration with appropriate
 * compiler flags, dependencies, and example code for different use cases.
 */
typedef enum {
    TEMPLATE_BASIC,            /**< Basic C project with standard structure */
    TEMPLATE_OPENMP,           /**< OpenMP parallel computing with shared memory */
    TEMPLATE_MPI,              /**< MPI message passing for distributed computing */
    TEMPLATE_IMAGE_PROCESSING, /**< Image processing with STB library */
    TEMPLATE_COMPUTER_VISION,  /**< Computer vision with STB + SDL2 */
    TEMPLATE_SDL2,             /**< SDL2 graphics and game development */
    TEMPLATE_SDL3,             /**< SDL3 next-generation graphics */
    TEMPLATE_CUDA,             /**< NVIDIA CUDA GPU computing */
    TEMPLATE_HPC,              /**< High Performance Computing (OpenMP + MPI + CUDA) */
    TEMPLATE_DATA_SCIENCE,     /**< Data science with GSL, CSV, and gnuplot */
    TEMPLATE_UNKNOWN           /**< Unknown or invalid template */
} template_type_t;

/**
 * @defgroup Configuration Configuration Management
 * @brief Configuration system for customizing CPB behavior
 * @{
 */

/**
 * @brief Main configuration structure for CPB
 *
 * This structure holds all configurable settings for CPB, including
 * compiler paths, library locations, tool paths, and behavioral flags.
 * Configuration is automatically loaded from ~/.config/cpb/config.ini
 * and can be modified using the 'cpb config' commands.
 */
typedef struct {
    /** @name Compiler Paths
     * @brief Configurable paths for different compilers
     * @{
     */
    char gcc_paths[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN]; /**< GCC compiler search paths */
    int gcc_paths_count;                                    /**< Number of GCC paths configured */
    char mpi_paths[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN]; /**< MPI compiler search paths */
    int mpi_paths_count;                                    /**< Number of MPI paths configured */
    /** @} */

    /** @name Library Paths
     * @brief Configurable paths for external libraries
     * @{
     */
    char sdl2_include_paths[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN]; /**< SDL2 header search paths */
    int sdl2_include_paths_count;                                   /**< Number of SDL2 include paths */
    char sdl2_lib_paths[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN];    /**< SDL2 library search paths */
    int sdl2_lib_paths_count;                                       /**< Number of SDL2 library paths */

    char sdl3_include_paths[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN]; /**< SDL3 header search paths */
    int sdl3_include_paths_count;                                   /**< Number of SDL3 include paths */
    char sdl3_lib_paths[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN];    /**< SDL3 library search paths */
    int sdl3_lib_paths_count;                                       /**< Number of SDL3 library paths */
    /** @} */

    /** @name Tool Paths
     * @brief Paths to external tools and utilities
     * @{
     */
    char gnuplot_path[MAX_CONFIG_VALUE_LEN];    /**< Path to gnuplot executable */
    char pkg_config_path[MAX_CONFIG_VALUE_LEN]; /**< Path to pkg-config executable */
    /** @} */

    /** @name Directory Configuration
     * @brief Important directory locations
     * @{
     */
    char cpb_data_dir[MAX_CONFIG_VALUE_LEN];    /**< CPB data directory (templates, frameworks) */
    char user_config_dir[MAX_CONFIG_VALUE_LEN]; /**< User configuration directory */
    /** @} */

    /** @name Version Requirements
     * @brief Minimum version requirements for tools
     * @{
     */
    int min_gcc_version; /**< Minimum required GCC version */
    /** @} */

    /** @name Behavioral Flags
     * @brief Flags that control CPB behavior
     * @{
     */
    int verbose_output;   /**< Enable verbose output (0=false, 1=true) */
    int skip_validation;  /**< Skip compiler/library validation (0=false, 1=true) */
    /** @} */
} cpb_config_t;

/** @} */ // end of Configuration group

/**
 * @brief Structure for holding multiple templates
 *
 * Used for multi-template projects where multiple templates are combined
 * to create projects with features from different templates.
 */
typedef struct {
    template_type_t templates[MAX_TEMPLATES]; /**< Array of template types */
    int count;                                /**< Number of templates in the set */
} template_set_t;

/**
 * @brief Project information structure
 *
 * Contains metadata about a CPB project including name, path, and
 * template information. Supports both single and multi-template projects.
 */
typedef struct {
    char name[MAX_NAME_LEN];         /**< Project name */
    char path[MAX_PATH_LEN];         /**< Project directory path */
    template_type_t template;        /**< Single template (for backward compatibility) */
    template_set_t template_set;     /**< Multi-template support */
} project_t;

/** @} */ // end of Templates group

/**
 * @defgroup Commands Command Handlers
 * @brief Command line interface and command processing
 * @{
 */

/**
 * @brief Print comprehensive help information
 *
 * Displays usage information, available commands, templates, and examples.
 */
void print_help(void);

/**
 * @brief Handle the 'create' command
 * @param argc Number of command line arguments
 * @param argv Array of command line arguments
 * @return 0 on success, non-zero on error
 *
 * Creates a new C project with the specified template(s). Supports both
 * single template and multi-template project creation.
 */
int handle_create_command(int argc, char *argv[]);

/**
 * @brief Handle the 'add' command
 * @param argc Number of command line arguments
 * @param argv Array of command line arguments
 * @return 0 on success, non-zero on error
 *
 * Adds libraries or test files to an existing CPB project.
 */
int handle_add_command(int argc, char *argv[]);

/**
 * @brief Handle the 'run' command
 * @param argc Number of command line arguments
 * @param argv Array of command line arguments
 * @return 0 on success, non-zero on error
 *
 * Builds and runs the current project.
 */
int handle_run_command(int argc, char *argv[]);

/**
 * @brief Handle the 'clean' command
 * @param argc Number of command line arguments
 * @param argv Array of command line arguments
 * @return 0 on success, non-zero on error
 *
 * Cleans build artifacts from the current project.
 */
int handle_clean_command(int argc, char *argv[]);

/**
 * @brief Handle the 'update' command
 * @param argc Number of command line arguments
 * @param argv Array of command line arguments
 * @return 0 on success, non-zero on error
 *
 * Updates project files (currently supports Makefile updates).
 */
int handle_update_command(int argc, char *argv[]);

/**
 * @brief Handle the 'config' command
 * @param argc Number of command line arguments
 * @param argv Array of command line arguments
 * @return 0 on success, non-zero on error
 *
 * Manages CPB configuration settings including viewing, setting,
 * and initializing configuration values.
 */
int handle_config_command(int argc, char *argv[]);

/** @} */ // end of Commands group

// Project creation functions
int create_project(const char *project_name, template_type_t template);
int create_project_multi(const char *project_name, template_set_t *templates);
int create_directory_structure(const char *project_path);
int generate_makefile(const char *project_path, template_type_t template);
int generate_makefile_multi(const char *project_path, const char *project_name, template_set_t *template_set);
int generate_enhanced_makefile(const char *project_name, bool has_libraries, bool has_tests, bool has_unity);
int generate_main_file(const char *project_path, template_type_t template);
int generate_main_file_multi(const char *project_path, template_set_t *template_set);
int generate_readme(const char *project_path, const char *project_name, template_type_t template);
int generate_readme_multi(const char *project_path, const char *project_name, template_set_t *template_set);
int copy_test_framework(const char *project_path);
int copy_image_processing_files(const char *project_path);

// Template functions
template_type_t parse_template(const char *template_str);
const char* template_to_string(template_type_t template);

// Multi-template functions
int parse_template_list(const char *template_str, template_set_t *template_set);
int validate_template_compatibility(template_set_t *template_set);
char* template_set_to_string(template_set_t *template_set);
int has_template(template_set_t *template_set, template_type_t template);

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

// Configuration management
int load_config(cpb_config_t *config);
int save_config(const cpb_config_t *config);
int init_default_config(cpb_config_t *config);
char* get_config_file_path(void);
char* get_config_dir_path(void);
cpb_config_t* get_global_config(void);

// Logging system
typedef enum {
    LOG_DEBUG,
    LOG_INFO,
    LOG_WARNING,
    LOG_ERROR
} log_level_t;

int init_logging(void);
void log_message(log_level_t level, const char* format, ...);
void log_debug(const char* format, ...);
void log_info(const char* format, ...);
void log_warning(const char* format, ...);
void log_error(const char* format, ...);
char* get_log_file_path(void);
void cleanup_logging(void);

#endif // CPB_H
