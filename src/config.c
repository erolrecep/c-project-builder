#include "cpb.h"
#include <sys/stat.h>
#include <pwd.h>

// Global configuration instance
static cpb_config_t g_config = {0};
static int g_config_loaded = 0;

// Get the global configuration instance
cpb_config_t* get_global_config(void) {
    if (!g_config_loaded) {
        init_default_config(&g_config);
        load_config(&g_config);
        g_config_loaded = 1;
    }
    return &g_config;
}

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
