/**
 * @file config.c
 * @brief Fully-Wired INI Configuration & Latched Logging System (RCRE-backed)
 *
 * Uses RCRE_Arena, RCRE_StrBuf, RCRE_StrBuilder, RCRE_SplitIter, and localtime_r().
 * Every exposed config key is persisted, parsed, displayed, and honored at runtime.
 */

#include "cpb.h"

#include <stdarg.h>
#include <string.h>
#include <time.h>

static cpb_config_t g_config = {0};
static bool         g_config_loaded = false;

static FILE* g_log_file = nullptr;
static bool  g_logging_initialized = false;
static bool  g_logging_failed = false;

void reset_global_config_cache(void) {
    g_config_loaded = false;
}

const char* get_config_dir_path(void) {
    static char config_dir[MAX_PATH_LEN];
    RCRE_StrBuf sb = RCRE_STRBUF_WRAP(config_dir);
    const char* home = getenv("HOME");
    if (home && home[0] != '\0') {
        (void)rcre_strbuf_fmt(&sb, "%s/.config/cpb", home);
    } else {
        (void)rcre_strbuf_copy(&sb, RCRE_STR(".cpb"));
    }
    return config_dir;
}

const char* get_config_file_path(void) {
    static char config_file[MAX_PATH_LEN];
    RCRE_StrBuf sb = RCRE_STRBUF_WRAP(config_file);
    (void)rcre_strbuf_fmt(&sb, "%s/config.ini", get_config_dir_path());
    return config_file;
}

const char* get_log_file_path(void) {
    static char log_file[MAX_PATH_LEN];
    RCRE_StrBuf sb = RCRE_STRBUF_WRAP(log_file);
    (void)rcre_strbuf_fmt(&sb, "%s/cpb.log", get_config_dir_path());
    return log_file;
}

static void copy_path_list(char dst[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN],
                           int* out_count,
                           const char* const* src,
                           int count) {
    int n = (count < MAX_CONFIG_PATHS) ? count : MAX_CONFIG_PATHS;
    *out_count = n;
    for (int i = 0; i < n; i++) {
        (void)rcre_cstr_copy_bounded(dst[i], MAX_CONFIG_VALUE_LEN, rcre_slice_from_cstr(src[i]));
    }
}

static void parse_colon_path_list(RCRE_Slice value,
                                  char dst[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN],
                                  int* out_count) {
    *out_count = 0;
    RCRE_SplitIter it = rcre_split_byte_init(value, ':');
    RCRE_Slice tok = {0};
    while (rcre_split_next(&it, &tok) && *out_count < MAX_CONFIG_PATHS) {
        tok = rcre_slice_trim_left_ascii(rcre_slice_trim_right_ascii(tok));
        if (tok.len == 0) continue;
        if (rcre_cstr_copy_bounded(dst[*out_count], MAX_CONFIG_VALUE_LEN, tok)) {
            (*out_count)++;
        }
    }
}

static void append_colon_path_list(RCRE_StrBuilder* sb,
                                   const char* key,
                                   const char paths[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN],
                                   int count) {
    (void)rcre_sb_append_fmt(sb, "%s=", key);
    for (int i = 0; i < count; i++) {
        if (i > 0) (void)rcre_sb_append_slice(sb, RCRE_STR(":"));
        (void)rcre_sb_append_slice(sb, rcre_slice_from_cstr(paths[i]));
    }
    (void)rcre_sb_append_slice(sb, RCRE_STR("\n"));
}

int init_default_config(cpb_config_t* config) {
    if (!config) return 1;
    memset(config, 0, sizeof(*config));

    const char* default_gcc[] = {
        "/opt/homebrew/bin",
        "/usr/local/bin",
        "/usr/bin",
        "/opt/local/bin"
    };
    copy_path_list(config->gcc_paths, &config->gcc_paths_count, default_gcc, 4);

    const char* default_mpi[] = {
        "/opt/homebrew/bin",
        "/usr/local/bin",
        "/usr/bin",
        "/opt/local/bin",
        "/opt/openmpi/bin",
        "/opt/mpich/bin"
    };
    copy_path_list(config->mpi_paths, &config->mpi_paths_count, default_mpi, 6);

    const char* default_inc[] = {
        "/opt/homebrew/include",
        "/usr/local/include",
        "/usr/include"
    };
    const char* default_lib[] = {
        "/opt/homebrew/lib",
        "/usr/local/lib",
        "/usr/lib"
    };
    copy_path_list(config->sdl2_include_paths, &config->sdl2_include_paths_count, default_inc, 3);
    copy_path_list(config->sdl2_lib_paths, &config->sdl2_lib_paths_count, default_lib, 3);
    copy_path_list(config->sdl3_include_paths, &config->sdl3_include_paths_count, default_inc, 3);
    copy_path_list(config->sdl3_lib_paths, &config->sdl3_lib_paths_count, default_lib, 3);

    (void)rcre_cstr_copy_bounded(config->gnuplot_path, sizeof(config->gnuplot_path), RCRE_STR("gnuplot"));
    (void)rcre_cstr_copy_bounded(config->pkg_config_path, sizeof(config->pkg_config_path), RCRE_STR("pkg-config"));
    (void)rcre_cstr_copy_bounded(config->rcre_prefix, sizeof(config->rcre_prefix), RCRE_STR(""));

    const char* home = getenv("HOME");
    if (home && home[0] != '\0') {
        RCRE_StrBuf data_sb = RCRE_STRBUF_WRAP(config->cpb_data_dir);
        (void)rcre_strbuf_fmt(&data_sb, "%s/.local/share/cpb", home);
        RCRE_StrBuf cfg_sb = RCRE_STRBUF_WRAP(config->user_config_dir);
        (void)rcre_strbuf_fmt(&cfg_sb, "%s/.config/cpb", home);
    } else {
        (void)rcre_cstr_copy_bounded(config->cpb_data_dir, sizeof(config->cpb_data_dir), RCRE_STR("/usr/local/share/cpb"));
        (void)rcre_cstr_copy_bounded(config->user_config_dir, sizeof(config->user_config_dir), RCRE_STR(".cpb"));
    }

    config->min_gcc_version = 13;
    config->verbose_output = false;
    config->skip_validation = false;
    config->default_rcre_mode = CPB_RCRE_MODE_VENDORED;
    config->default_test_fw = CPB_TEST_RCRE;
    return 0;
}

static void parse_config_line(RCRE_Slice line, cpb_config_t* config) {
    line = rcre_slice_trim_left_ascii(rcre_slice_trim_right_ascii(line));
    if (line.len == 0 || line.data[0] == '#' || line.data[0] == '[') {
        return;
    }

    size_t eq_pos = rcre_slice_find(line, RCRE_STR("="));
    if (eq_pos == RCRE_NPOS || eq_pos == 0) {
        return;
    }

    RCRE_Slice key = rcre_slice_trim_right_ascii(rcre_slice_sub(line, 0, eq_pos));
    RCRE_Slice val = rcre_slice_trim_left_ascii(rcre_slice_sub(line, eq_pos + 1, line.len));

    if (rcre_slice_eq(key, RCRE_STR("min_gcc_version"))) {
        int64_t parsed = 0;
        if (rcre_slice_parse_i64(val, &parsed) && parsed >= 1 && parsed <= 99) {
            config->min_gcc_version = (int)parsed;
        }
    } else if (rcre_slice_eq(key, RCRE_STR("verbose_output"))) {
        bool b = false;
        if (rcre_slice_parse_bool(val, &b)) config->verbose_output = b;
    } else if (rcre_slice_eq(key, RCRE_STR("skip_validation"))) {
        bool b = false;
        if (rcre_slice_parse_bool(val, &b)) config->skip_validation = b;
    } else if (rcre_slice_eq(key, RCRE_STR("default_rcre_mode"))) {
        if (rcre_slice_eq(val, RCRE_STR("system"))) {
            config->default_rcre_mode = CPB_RCRE_MODE_SYSTEM;
        } else if (rcre_slice_eq(val, RCRE_STR("vendored"))) {
            config->default_rcre_mode = CPB_RCRE_MODE_VENDORED;
        }
    } else if (rcre_slice_eq(key, RCRE_STR("default_test_fw"))) {
        if (rcre_slice_eq(val, RCRE_STR("unity"))) {
            config->default_test_fw = CPB_TEST_UNITY;
        } else if (rcre_slice_eq(val, RCRE_STR("rcre"))) {
            config->default_test_fw = CPB_TEST_RCRE;
        }
    } else if (rcre_slice_eq(key, RCRE_STR("gnuplot_path"))) {
        (void)rcre_cstr_copy_bounded(config->gnuplot_path, sizeof(config->gnuplot_path), val);
    } else if (rcre_slice_eq(key, RCRE_STR("pkg_config_path"))) {
        (void)rcre_cstr_copy_bounded(config->pkg_config_path, sizeof(config->pkg_config_path), val);
    } else if (rcre_slice_eq(key, RCRE_STR("cpb_data_dir"))) {
        (void)rcre_cstr_copy_bounded(config->cpb_data_dir, sizeof(config->cpb_data_dir), val);
    } else if (rcre_slice_eq(key, RCRE_STR("rcre_prefix"))) {
        (void)rcre_cstr_copy_bounded(config->rcre_prefix, sizeof(config->rcre_prefix), val);
    } else if (rcre_slice_eq(key, RCRE_STR("gcc_paths"))) {
        parse_colon_path_list(val, config->gcc_paths, &config->gcc_paths_count);
    } else if (rcre_slice_eq(key, RCRE_STR("mpi_paths"))) {
        parse_colon_path_list(val, config->mpi_paths, &config->mpi_paths_count);
    } else if (rcre_slice_eq(key, RCRE_STR("sdl2_include_paths"))) {
        parse_colon_path_list(val, config->sdl2_include_paths, &config->sdl2_include_paths_count);
    } else if (rcre_slice_eq(key, RCRE_STR("sdl2_lib_paths"))) {
        parse_colon_path_list(val, config->sdl2_lib_paths, &config->sdl2_lib_paths_count);
    } else if (rcre_slice_eq(key, RCRE_STR("sdl3_include_paths"))) {
        parse_colon_path_list(val, config->sdl3_include_paths, &config->sdl3_include_paths_count);
    } else if (rcre_slice_eq(key, RCRE_STR("sdl3_lib_paths"))) {
        parse_colon_path_list(val, config->sdl3_lib_paths, &config->sdl3_lib_paths_count);
    }
}

int load_config_from_path(cpb_config_t* config, const char* path) {
    if (!config || !path) return 1;
    if (!cpb_is_regular_file(path)) {
        return 0; /* Missing config file is normal; keep defaults */
    }

    RCRE_Arena* arena = rcre_arena_create(64 * 1024);
    if (!arena) return 1;

    RCRE_Slice content = {0};
    if (cpb_read_file(arena, path, &content) != 0) {
        rcre_arena_destroy(arena);
        return 1;
    }

    RCRE_Slice cursor = content;
    RCRE_Slice line = {0};
    while (rcre_split_line_next(&cursor, &line)) {
        parse_config_line(line, config);
    }

    rcre_arena_destroy(arena);
    return 0;
}

int load_config(cpb_config_t* config) {
    return load_config_from_path(config, get_config_file_path());
}

int save_config_to_path(const cpb_config_t* config, const char* path) {
    if (!config || !path) return 1;

    RCRE_Slice dir_slice = rcre_path_dirname(rcre_slice_from_cstr(path));
    if (dir_slice.len > 0) {
        RCRE_STRBUF_STACK(dir_buf, MAX_PATH_LEN);
        if (!rcre_strbuf_copy(&dir_buf, dir_slice) || cpb_mkdir_p(rcre_strbuf_cstr(&dir_buf)) != 0) {
            return 1;
        }
    }

    RCRE_Arena* arena = rcre_arena_create(32 * 1024);
    if (!arena) return 1;

    RCRE_StrBuilder sb = rcre_sb_init(arena, 8192);
    (void)rcre_sb_append_slice(&sb, RCRE_STR(
        "# C Project Builder (CPB) Configuration File\n"
        "# Managed via 'cpb config set <key> <value>'\n\n"
        "[General]\n"));
    (void)rcre_sb_append_fmt(&sb, "min_gcc_version=%d\n", config->min_gcc_version);
    (void)rcre_sb_append_fmt(&sb, "verbose_output=%s\n", config->verbose_output ? "true" : "false");
    (void)rcre_sb_append_fmt(&sb, "skip_validation=%s\n", config->skip_validation ? "true" : "false");
    (void)rcre_sb_append_fmt(&sb, "default_rcre_mode=%s\n", cpb_rcre_mode_to_string(config->default_rcre_mode));
    (void)rcre_sb_append_fmt(&sb, "default_test_fw=%s\n\n", cpb_test_fw_to_string(config->default_test_fw));

    (void)rcre_sb_append_slice(&sb, RCRE_STR("[Tools]\n"));
    (void)rcre_sb_append_fmt(&sb, "gnuplot_path=%s\n", config->gnuplot_path);
    (void)rcre_sb_append_fmt(&sb, "pkg_config_path=%s\n\n", config->pkg_config_path);

    (void)rcre_sb_append_slice(&sb, RCRE_STR("[Directories]\n"));
    (void)rcre_sb_append_fmt(&sb, "cpb_data_dir=%s\n", config->cpb_data_dir);
    (void)rcre_sb_append_fmt(&sb, "rcre_prefix=%s\n\n", config->rcre_prefix);

    (void)rcre_sb_append_slice(&sb, RCRE_STR("[SearchPaths]\n"));
    append_colon_path_list(&sb, "gcc_paths", config->gcc_paths, config->gcc_paths_count);
    append_colon_path_list(&sb, "mpi_paths", config->mpi_paths, config->mpi_paths_count);
    append_colon_path_list(&sb, "sdl2_include_paths", config->sdl2_include_paths, config->sdl2_include_paths_count);
    append_colon_path_list(&sb, "sdl2_lib_paths", config->sdl2_lib_paths, config->sdl2_lib_paths_count);
    append_colon_path_list(&sb, "sdl3_include_paths", config->sdl3_include_paths, config->sdl3_include_paths_count);
    append_colon_path_list(&sb, "sdl3_lib_paths", config->sdl3_lib_paths, config->sdl3_lib_paths_count);

    int rc = cpb_write_file(path, rcre_sb_to_slice(&sb));
    rcre_arena_destroy(arena);
    return rc;
}

int save_config(const cpb_config_t* config) {
    return save_config_to_path(config, get_config_file_path());
}

cpb_config_t* get_global_config(void) {
    if (!g_config_loaded) {
        (void)init_default_config(&g_config);
        (void)load_config(&g_config);
        g_config_loaded = true;
    }
    return &g_config;
}

/* ========================================================================= */
/* Logging (recursive mkdir_p, localtime_r, latched failure guard)           */
/* ========================================================================= */

static void format_timestamp(char* buf, size_t cap) {
    time_t now = time(nullptr);
    struct tm tm_buf;
    if (localtime_r(&now, &tm_buf) != nullptr) {
        (void)strftime(buf, cap, "%Y-%m-%d %H:%M:%S", &tm_buf);
    } else {
        (void)rcre_cstr_copy_bounded(buf, cap, RCRE_STR("0000-00-00 00:00:00"));
    }
}

static const char* log_level_label(log_level_t level) {
    switch (level) {
        case LOG_DEBUG:   return "DEBUG";
        case LOG_INFO:    return "INFO";
        case LOG_WARNING: return "WARN";
        case LOG_ERROR:   return "ERROR";
        default:          return "INFO";
    }
}

int init_logging(void) {
    if (g_logging_initialized) return 0;
    if (g_logging_failed) return 1;

    const char* config_dir = get_config_dir_path();
    const char* log_file = get_log_file_path();

    if (cpb_mkdir_p(config_dir) != 0) {
        g_logging_failed = true;
        fprintf(stderr, "Warning: Could not create log directory '%s' (logging disabled)\n", config_dir);
        return 1;
    }

    g_log_file = fopen(log_file, "a");
    if (!g_log_file) {
        g_logging_failed = true;
        fprintf(stderr, "Warning: Could not open log file '%s' (logging disabled)\n", log_file);
        return 1;
    }

    g_logging_initialized = true;
    log_info("CPB v%s session started", CPB_VERSION);
    return 0;
}

void cleanup_logging(void) {
    if (g_log_file) {
        log_info("CPB session finished");
        fclose(g_log_file);
        g_log_file = nullptr;
    }
    g_logging_initialized = false;
    g_logging_failed = false;
}

static void log_vmessage(log_level_t level, const char* format, va_list args) {
    if (!g_logging_initialized && !g_logging_failed) {
        (void)init_logging();
    }

    RCRE_STRBUF_STACK(msg_buf, 1024);
    (void)rcre_strbuf_vfmt(&msg_buf, format, args);

    if (g_log_file) {
        char ts[32];
        format_timestamp(ts, sizeof(ts));
        fprintf(g_log_file, "[%s] [%s] %s\n", ts, log_level_label(level), rcre_strbuf_cstr(&msg_buf));
        fflush(g_log_file);
    }

    /* Honor verbose_output config setting cleanly */
    if (g_config_loaded && g_config.verbose_output && level != LOG_DEBUG) {
        fprintf(stderr, "[cpb:%s] %s\n", log_level_label(level), rcre_strbuf_cstr(&msg_buf));
    }
}

void log_message(log_level_t level, const char* format, ...) {
    va_list args;
    va_start(args, format);
    log_vmessage(level, format, args);
    va_end(args);
}

void log_debug(const char* format, ...) {
    va_list args;
    va_start(args, format);
    log_vmessage(LOG_DEBUG, format, args);
    va_end(args);
}

void log_info(const char* format, ...) {
    va_list args;
    va_start(args, format);
    log_vmessage(LOG_INFO, format, args);
    va_end(args);
}

void log_warning(const char* format, ...) {
    va_list args;
    va_start(args, format);
    log_vmessage(LOG_WARNING, format, args);
    va_end(args);
}

void log_error(const char* format, ...) {
    va_list args;
    va_start(args, format);
    log_vmessage(LOG_ERROR, format, args);
    va_end(args);
}
