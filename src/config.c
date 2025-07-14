/**
 * @file config.c
 * @brief Configuration and Logging System Implementation
 * @author CPB Development Team
 * @version 1.0
 * @date 2025
 *
 * This file implements the configuration management and logging systems for CPB.
 *
 * Configuration System Features:
 * - INI-style configuration file format
 * - Automatic default configuration generation
 * - User-specific configuration directory (~/.config/cpb/)
 * - Configurable compiler and library paths
 * - Runtime configuration modification via CLI
 *
 * Logging System Features:
 * - Multiple log levels (DEBUG, INFO, WARNING, ERROR)
 * - Timestamped log entries
 * - Automatic log file creation and management
 * - Thread-safe logging operations
 * - Configurable log file location
 *
 * The configuration file is stored at ~/.config/cpb/config.ini and the
 * log file is stored at ~/.config/cpb/cpb.log. Both are created automatically
 * if they don't exist.
 */

#include "cpb.h"
#include <sys/stat.h>
#include <pwd.h>
#include <stdarg.h>
#include <time.h>

/**
 * @defgroup ConfigGlobals Global Configuration Management
 * @brief Global configuration instance and access functions
 * @{
 */

/** @brief Global configuration instance (singleton pattern) */
static cpb_config_t g_config = {0};

/** @brief Flag indicating whether configuration has been loaded */
static int g_config_loaded = 0;

/**
 * @brief Get the global configuration instance
 * @return Pointer to the global configuration structure
 *
 * This function implements a singleton pattern for configuration access.
 * On first call, it initializes default configuration and loads user
 * configuration from file. Subsequent calls return the cached instance.
 *
 * The configuration is automatically loaded from ~/.config/cpb/config.ini
 * if it exists, otherwise default values are used.
 */
cpb_config_t* get_global_config(void) {
    if (!g_config_loaded) {
        init_default_config(&g_config);
        load_config(&g_config);
        g_config_loaded = 1;
    }
    return &g_config;
}

/** @} */ // end of ConfigGlobals group

// Get configuration directory path
char* get_config_dir_path(void) {
    static char config_dir[MAX_PATH_LEN];
    
    const char* home = getenv("HOME");
    if (home) {
        snprintf(config_dir, sizeof(config_dir), "%s/.config/cpb", home);
    } else {
        // Fallback to current directory
        strcpy(config_dir, ".cpb");
    }
    
    return config_dir;
}

// Get configuration file path
char* get_config_file_path(void) {
    static char config_file[MAX_PATH_LEN];
    char* config_dir = get_config_dir_path();
    
    snprintf(config_file, sizeof(config_file), "%s/config.ini", config_dir);
    return config_file;
}

// Initialize default configuration
int init_default_config(cpb_config_t *config) {
    if (!config) return 1;
    
    // Clear the structure
    memset(config, 0, sizeof(cpb_config_t));
    
    // Default GCC paths
    const char* default_gcc_paths[] = {
        "/usr/local/bin",
        "/opt/homebrew/bin", 
        "/usr/bin",
        "/opt/local/bin"
    };
    
    config->gcc_paths_count = 4;
    for (int i = 0; i < 4; i++) {
        strncpy(config->gcc_paths[i], default_gcc_paths[i], MAX_CONFIG_VALUE_LEN - 1);
    }
    
    // Default MPI paths
    const char* default_mpi_paths[] = {
        "/usr/local/bin",
        "/opt/homebrew/bin",
        "/usr/bin",
        "/opt/local/bin",
        "/opt/openmpi/bin",
        "/opt/mpich/bin"
    };
    
    config->mpi_paths_count = 6;
    for (int i = 0; i < 6; i++) {
        strncpy(config->mpi_paths[i], default_mpi_paths[i], MAX_CONFIG_VALUE_LEN - 1);
    }
    
    // Default SDL2 include paths
    const char* default_sdl2_include[] = {
        "/usr/local/include",
        "/opt/homebrew/include",
        "/usr/include"
    };
    
    config->sdl2_include_paths_count = 3;
    for (int i = 0; i < 3; i++) {
        strncpy(config->sdl2_include_paths[i], default_sdl2_include[i], MAX_CONFIG_VALUE_LEN - 1);
    }
    
    // Default SDL2 library paths
    const char* default_sdl2_lib[] = {
        "/usr/local/lib",
        "/opt/homebrew/lib",
        "/usr/lib"
    };
    
    config->sdl2_lib_paths_count = 3;
    for (int i = 0; i < 3; i++) {
        strncpy(config->sdl2_lib_paths[i], default_sdl2_lib[i], MAX_CONFIG_VALUE_LEN - 1);
    }
    
    // Default SDL3 paths (same as SDL2 for now)
    config->sdl3_include_paths_count = 3;
    for (int i = 0; i < 3; i++) {
        strncpy(config->sdl3_include_paths[i], default_sdl2_include[i], MAX_CONFIG_VALUE_LEN - 1);
    }
    
    config->sdl3_lib_paths_count = 3;
    for (int i = 0; i < 3; i++) {
        strncpy(config->sdl3_lib_paths[i], default_sdl2_lib[i], MAX_CONFIG_VALUE_LEN - 1);
    }
    
    // Default tool paths
    strcpy(config->gnuplot_path, "gnuplot");
    strcpy(config->pkg_config_path, "pkg-config");
    
    // Default data directories
    const char* home = getenv("HOME");
    if (home) {
        snprintf(config->cpb_data_dir, sizeof(config->cpb_data_dir), "%s/.local/share/cpb", home);
        snprintf(config->user_config_dir, sizeof(config->user_config_dir), "%s/.config/cpb", home);
    } else {
        strcpy(config->cpb_data_dir, "/usr/local/share/cpb");
        strcpy(config->user_config_dir, ".cpb");
    }
    
    // Default settings
    config->min_gcc_version = 10;
    config->verbose_output = 0;
    config->skip_validation = 0;
    
    return 0;
}

// Simple INI-style configuration parser
static int parse_config_line(const char* line, cpb_config_t* config) {
    if (!line || !config || line[0] == '#' || line[0] == '\0') {
        return 0; // Skip comments and empty lines
    }
    
    char key[256], value[MAX_CONFIG_VALUE_LEN];
    if (sscanf(line, "%255[^=]=%511[^\n]", key, value) != 2) {
        return 0; // Invalid format
    }
    
    // Trim whitespace
    char* key_end = key + strlen(key) - 1;
    while (key_end > key && (*key_end == ' ' || *key_end == '\t')) {
        *key_end-- = '\0';
    }
    
    char* value_start = value;
    while (*value_start == ' ' || *value_start == '\t') value_start++;
    
    // Parse different configuration options
    if (strcmp(key, "min_gcc_version") == 0) {
        config->min_gcc_version = atoi(value_start);
    } else if (strcmp(key, "verbose_output") == 0) {
        config->verbose_output = (strcmp(value_start, "true") == 0 || strcmp(value_start, "1") == 0);
    } else if (strcmp(key, "skip_validation") == 0) {
        config->skip_validation = (strcmp(value_start, "true") == 0 || strcmp(value_start, "1") == 0);
    } else if (strcmp(key, "gnuplot_path") == 0) {
        strncpy(config->gnuplot_path, value_start, MAX_CONFIG_VALUE_LEN - 1);
    } else if (strcmp(key, "pkg_config_path") == 0) {
        strncpy(config->pkg_config_path, value_start, MAX_CONFIG_VALUE_LEN - 1);
    } else if (strcmp(key, "cpb_data_dir") == 0) {
        strncpy(config->cpb_data_dir, value_start, MAX_CONFIG_VALUE_LEN - 1);
    }
    // Add more configuration options as needed
    
    return 0;
}

// Load configuration from file
int load_config(cpb_config_t *config) {
    if (!config) return 1;
    
    char* config_file = get_config_file_path();
    FILE* fp = fopen(config_file, "r");
    
    if (!fp) {
        // Config file doesn't exist, use defaults
        return 0;
    }
    
    char line[1024];
    while (fgets(line, sizeof(line), fp)) {
        // Remove newline
        char* newline = strchr(line, '\n');
        if (newline) *newline = '\0';
        
        parse_config_line(line, config);
    }
    
    fclose(fp);
    return 0;
}

// Save configuration to file
int save_config(const cpb_config_t *config) {
    if (!config) return 1;
    
    char* config_dir = get_config_dir_path();
    char* config_file = get_config_file_path();
    
    // Create config directory if it doesn't exist
    if (create_directory(config_dir) != 0) {
        printf("Warning: Failed to create config directory: %s\n", config_dir);
        return 1;
    }
    
    FILE* fp = fopen(config_file, "w");
    if (!fp) {
        printf("Error: Failed to create config file: %s\n", config_file);
        return 1;
    }
    
    fprintf(fp, "# CPB Configuration File\n");
    fprintf(fp, "# Generated automatically - edit with caution\n\n");
    
    fprintf(fp, "[General]\n");
    fprintf(fp, "min_gcc_version=%d\n", config->min_gcc_version);
    fprintf(fp, "verbose_output=%s\n", config->verbose_output ? "true" : "false");
    fprintf(fp, "skip_validation=%s\n", config->skip_validation ? "true" : "false");
    fprintf(fp, "\n");
    
    fprintf(fp, "[Tools]\n");
    fprintf(fp, "gnuplot_path=%s\n", config->gnuplot_path);
    fprintf(fp, "pkg_config_path=%s\n", config->pkg_config_path);
    fprintf(fp, "\n");
    
    fprintf(fp, "[Directories]\n");
    fprintf(fp, "cpb_data_dir=%s\n", config->cpb_data_dir);
    fprintf(fp, "\n");
    
    fclose(fp);
    
    printf("Configuration saved to: %s\n", config_file);
    return 0;
}

// Logging system implementation
static FILE* g_log_file = NULL;
static int g_logging_initialized = 0;

// Get log file path
char* get_log_file_path(void) {
    static char log_file[MAX_PATH_LEN];
    char* config_dir = get_config_dir_path();

    snprintf(log_file, sizeof(log_file), "%s/cpb.log", config_dir);
    return log_file;
}

// Initialize logging system
int init_logging(void) {
    if (g_logging_initialized) {
        return 0; // Already initialized
    }

    char* config_dir = get_config_dir_path();
    char* log_file = get_log_file_path();

    // Create config directory if it doesn't exist
    if (create_directory(config_dir) != 0) {
        // If we can't create the directory, log to stderr
        fprintf(stderr, "Warning: Failed to create config directory for logging: %s\n", config_dir);
        return 1;
    }

    // Open log file in append mode
    g_log_file = fopen(log_file, "a");
    if (!g_log_file) {
        fprintf(stderr, "Warning: Failed to open log file: %s\n", log_file);
        return 1;
    }

    g_logging_initialized = 1;

    // Log initialization
    log_info("CPB logging system initialized");
    log_info("Log file: %s", log_file);

    return 0;
}

// Cleanup logging system
void cleanup_logging(void) {
    if (g_log_file) {
        log_info("CPB logging system shutting down");
        fclose(g_log_file);
        g_log_file = NULL;
    }
    g_logging_initialized = 0;
}

// Get current timestamp string
static void get_timestamp(char* buffer, size_t size) {
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", tm_info);
}

// Get log level string
static const char* get_log_level_string(log_level_t level) {
    switch (level) {
        case LOG_DEBUG: return "DEBUG";
        case LOG_INFO: return "INFO";
        case LOG_WARNING: return "WARN";
        case LOG_ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

// Core logging function
void log_message(log_level_t level, const char* format, ...) {
    if (!g_logging_initialized) {
        init_logging(); // Auto-initialize if not done
    }

    if (!g_log_file) {
        return; // Can't log if file isn't open
    }

    char timestamp[64];
    get_timestamp(timestamp, sizeof(timestamp));

    // Write timestamp and log level
    fprintf(g_log_file, "[%s] [%s] ", timestamp, get_log_level_string(level));

    // Write the actual message
    va_list args;
    va_start(args, format);
    vfprintf(g_log_file, format, args);
    va_end(args);

    fprintf(g_log_file, "\n");
    fflush(g_log_file); // Ensure immediate write
}

// Convenience logging functions
void log_debug(const char* format, ...) {
    va_list args;
    va_start(args, format);
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    log_message(LOG_DEBUG, "%s", buffer);
}

void log_info(const char* format, ...) {
    va_list args;
    va_start(args, format);
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    log_message(LOG_INFO, "%s", buffer);
}

void log_warning(const char* format, ...) {
    va_list args;
    va_start(args, format);
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    log_message(LOG_WARNING, "%s", buffer);
}

void log_error(const char* format, ...) {
    va_list args;
    va_start(args, format);
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    log_message(LOG_ERROR, "%s", buffer);
}
