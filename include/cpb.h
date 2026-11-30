/**
 * @file cpb.h
 * @brief C Project Builder (CPB) v2.0 — RCRE-Powered ISO C23 Core Header
 *
 * License: GNU AGPL-3.0 / Commercial (aligned with RCRE)
 *
 * Architectural guarantees:
 *  - Strict ISO C23 (-std=c2x)
 *  - Powered by RCRE_Arena + rcre_str.h (RCRE_Slice, RCRE_StrBuf, RCRE_StrBuilder)
 *  - Legacy unsafe C string APIs poisoned at compile time via RCRE_BAN_UNSAFE_CSTR
 *  - Unified template_set_t pipeline for single, multi-template, and update flows
 */

#ifndef CPB_H
#define CPB_H

#if defined(__linux__)
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#endif

/* Enforce safe string operations across every CPB translation unit */
#ifndef CPB_ALLOW_LEGACY_CSTR
#define RCRE_BAN_UNSAFE_CSTR
#endif

#include "rcre_core.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define CPB_VERSION "2.0.0"

#define MAX_PATH_LEN         1024
#define MAX_NAME_LEN         128
#define MAX_TEMPLATES        12
#define MAX_CONFIG_PATHS     8
#define MAX_CONFIG_VALUE_LEN 512

/* ========================================================================= */
/* 1. Templates, Profiles & Project Specification                            */
/* ========================================================================= */

typedef enum {
    TEMPLATE_BASIC = 0,
    TEMPLATE_RCRE,
    TEMPLATE_DATA_SCIENCE,
    TEMPLATE_IMAGE_PROCESSING,
    TEMPLATE_COMPUTER_VISION,
    TEMPLATE_NLP,
    TEMPLATE_HPC,
    TEMPLATE_OPENMP,
    TEMPLATE_MPI,
    TEMPLATE_SDL2,
    TEMPLATE_SDL3,
    TEMPLATE_CUDA,
    TEMPLATE_COUNT,
    TEMPLATE_UNKNOWN = -1
} template_type_t;

typedef enum {
    CPB_RCRE_MODE_VENDORED = 0, /* Copy rcre_<profile>.h + isolated src/rcre_impl.c */
    CPB_RCRE_MODE_SYSTEM   = 1  /* Link via pkg-config rcre / librcre.a */
} cpb_rcre_mode_t;

typedef enum {
    CPB_RCRE_PROFILE_NONE = 0,
    CPB_RCRE_PROFILE_CORE,
    CPB_RCRE_PROFILE_CV,
    CPB_RCRE_PROFILE_DS,
    CPB_RCRE_PROFILE_FULL
} cpb_rcre_profile_t;

typedef enum {
    CPB_TEST_RCRE  = 0, /* Default: RCRE header-only test_framework.h */
    CPB_TEST_UNITY = 1  /* Opt-in: Unity framework (--test=unity) */
} cpb_test_fw_t;

typedef enum {
    CPB_STD_C23 = 0, /* Default: -std=c2x */
    CPB_STD_C99 = 1  /* Opt-in: -std=c99 (non-RCRE templates only) */
} cpb_c_std_t;

typedef struct {
    template_type_t templates[MAX_TEMPLATES];
    int             count;
} template_set_t;

typedef struct {
    template_type_t    id;
    const char*        name;
    const char*        summary;
    const char*        template_file; /* Relative to assets/templates/ */
    const char*        dest_main;     /* Usually "src/main.c" or "src/main.cu" */
    bool               uses_rcre;
    cpb_rcre_profile_t min_profile;
    bool               requires_openmp;
    bool               requires_mpi;
    bool               requires_sdl2;
    bool               requires_sdl3;
    bool               requires_cuda;
} cpb_template_meta_t;

typedef struct {
    char               name[MAX_NAME_LEN];
    template_set_t     templates;
    cpb_rcre_mode_t    rcre_mode;
    cpb_rcre_profile_t rcre_profile;
    bool               profile_explicit;
    cpb_test_fw_t      test_fw;
    cpb_c_std_t        c_std;
} cpb_project_spec_t;

/* ========================================================================= */
/* 2. Configuration & Logging                                                */
/* ========================================================================= */

typedef struct {
    char gcc_paths[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN];
    int  gcc_paths_count;
    char mpi_paths[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN];
    int  mpi_paths_count;

    char sdl2_include_paths[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN];
    int  sdl2_include_paths_count;
    char sdl2_lib_paths[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN];
    int  sdl2_lib_paths_count;

    char sdl3_include_paths[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN];
    int  sdl3_include_paths_count;
    char sdl3_lib_paths[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN];
    int  sdl3_lib_paths_count;

    char gnuplot_path[MAX_CONFIG_VALUE_LEN];
    char pkg_config_path[MAX_CONFIG_VALUE_LEN];
    char cpb_data_dir[MAX_CONFIG_VALUE_LEN];
    char rcre_prefix[MAX_CONFIG_VALUE_LEN];
    char user_config_dir[MAX_CONFIG_VALUE_LEN];

    int             min_gcc_version;
    bool            verbose_output;
    bool            skip_validation;
    cpb_rcre_mode_t default_rcre_mode;
    cpb_test_fw_t   default_test_fw;
} cpb_config_t;

typedef enum {
    LOG_DEBUG = 0,
    LOG_INFO,
    LOG_WARNING,
    LOG_ERROR
} log_level_t;

int           init_default_config(cpb_config_t* config);
int           load_config(cpb_config_t* config);
int           save_config(const cpb_config_t* config);
int           load_config_from_path(cpb_config_t* config, const char* path);
int           save_config_to_path(const cpb_config_t* config, const char* path);
cpb_config_t* get_global_config(void);
void          reset_global_config_cache(void);
const char*   get_config_dir_path(void);
const char*   get_config_file_path(void);
const char*   get_log_file_path(void);

int  init_logging(void);
void cleanup_logging(void);
void log_message(log_level_t level, const char* format, ...);
void log_debug(const char* format, ...);
void log_info(const char* format, ...);
void log_warning(const char* format, ...);
void log_error(const char* format, ...);

/* ========================================================================= */
/* 3. Safe POSIX Filesystem & Validation (cpb_fs.c)                          */
/* ========================================================================= */

int  cpb_mkdir_p(const char* path);
bool cpb_path_exists(const char* path);
bool cpb_is_regular_file(const char* path);
bool cpb_is_directory(const char* path);
bool cpb_is_executable(const char* path);
int  cpb_write_file(const char* path, RCRE_Slice content);
int  cpb_write_cstr(const char* path, const char* content);
int  cpb_read_file(RCRE_Arena* arena, const char* path, RCRE_Slice* out_slice);
int  cpb_copy_file(const char* src_path, const char* dst_path);
int  cpb_remove_tree(const char* path);
int  cpb_count_c_files(const char* dir_path, bool skip_test_framework);

bool cpb_is_valid_project_name(const char* name);
bool cpb_is_valid_c_identifier(const char* name);
int  cpb_resolve_asset_path(const char* rel_path, char* out_path, size_t out_cap);
void cpb_set_argv0(const char* argv0);

/* ========================================================================= */
/* 4. Template Registry & Project Manifest (registry.c)                      */
/* ========================================================================= */

const cpb_template_meta_t* cpb_get_template_meta(template_type_t t);
template_type_t            parse_template(const char* template_str);
const char*                template_to_string(template_type_t t);
int                        parse_template_list(const char* template_str, template_set_t* out_set);
bool                       has_template(const template_set_t* set, template_type_t t);
int                        validate_template_compatibility(const template_set_t* set, cpb_c_std_t c_std);
template_type_t            cpb_select_primary_template(const template_set_t* set);
cpb_rcre_profile_t         cpb_resolve_rcre_profile(const cpb_project_spec_t* spec);
const char*                cpb_rcre_profile_to_string(cpb_rcre_profile_t p);
cpb_rcre_profile_t         cpb_parse_rcre_profile(const char* s);
const char*                cpb_rcre_profile_header_name(cpb_rcre_profile_t p);
const char*                cpb_rcre_mode_to_string(cpb_rcre_mode_t m);
const char*                cpb_test_fw_to_string(cpb_test_fw_t fw);
const char*                cpb_c_std_to_string(cpb_c_std_t std);
RCRE_Slice                 template_set_to_slice(RCRE_Arena* arena, const template_set_t* set);

int cpb_write_manifest(const char* project_path, const cpb_project_spec_t* spec);
int cpb_read_manifest(const char* project_path, cpb_project_spec_t* out_spec);

/* ========================================================================= */
/* 5. Toolchain & Dependency Probes (probes.c)                               */
/* ========================================================================= */

int  cpb_probe_gcc(char* out_path, size_t out_cap, int min_version);
bool cpb_validate_openmp(void);
int  cpb_probe_mpi(char* out_path, size_t out_cap);
bool cpb_validate_mpi(void);
bool cpb_validate_sdl2(void);
bool cpb_validate_sdl3(void);
bool cpb_validate_cuda(void);
bool cpb_probe_system_rcre(char* out_cflags, size_t cflags_cap, char* out_ldflags, size_t ldflags_cap);
int  cpb_run_cmd_capture_first_line(const char* const argv[], char* out_line, size_t out_cap);
int  cpb_run_cmd_quiet(const char* const argv[]);

/* ========================================================================= */
/* 6. Unified Generators & Project Operations                                */
/* ========================================================================= */

int generate_project_makefile(const char* project_path, const cpb_project_spec_t* spec);
int generate_project_readme(const char* project_path, const cpb_project_spec_t* spec);
int create_project_from_spec(const cpb_project_spec_t* spec);

int add_library(const char* library_name);
int add_test_file(const char* test_name, const char* library_name, bool override_fw, cpb_test_fw_t fw);

int run_project(void);
int clean_project(void);
int update_makefile(void);

/* ========================================================================= */
/* 7. CLI Command Handlers                                                   */
/* ========================================================================= */

void print_help(void);
void print_templates_catalog(void);
int  handle_create_command(int argc, char* argv[]);
int  handle_add_command(int argc, char* argv[]);
int  handle_run_command(int argc, char* argv[]);
int  handle_clean_command(int argc, char* argv[]);
int  handle_update_command(int argc, char* argv[]);
int  handle_config_command(int argc, char* argv[]);

#endif /* CPB_H */
