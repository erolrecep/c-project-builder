#include "cpb.h"

int create_project(const char *project_name, template_type_t template) {
    log_info("Creating project '%s' with template '%s'", project_name, template_to_string(template));

    char project_path[MAX_PATH_LEN];
    snprintf(project_path, sizeof(project_path), "./%s", project_name);

    // Check if project already exists
    if (file_exists(project_path)) {
        log_error("Project '%s' already exists at path: %s", project_name, project_path);
        printf("Error: Project '%s' already exists\n", project_name);
        return 1;
    }

    // Validate compiler requirements for specific templates
    if (template == TEMPLATE_OPENMP || template == TEMPLATE_HPC) {
        log_info("Validating OpenMP compiler for template: %s", template_to_string(template));
        if (!validate_openmp_compiler()) {
            log_error("OpenMP compiler validation failed for project '%s'", project_name);
            printf("Cannot create OpenMP project due to compiler requirements.\n");
            return 1;
        }
        log_info("OpenMP compiler validation successful");
    }

    if (template == TEMPLATE_MPI || template == TEMPLATE_HPC) {
        if (!validate_mpi_compiler()) {
            printf("Cannot create MPI project due to compiler requirements.\n");
            return 1;
        }
    }

    // For HPC template, validate all parallel programming requirements
    if (template == TEMPLATE_HPC) {
        printf("Validating HPC requirements (OpenMP + MPI + pthreads)...\n");

        // Check for pthreads (usually available on Unix systems)
        char pthread_test[512];
        snprintf(pthread_test, sizeof(pthread_test),
                "echo '#include <pthread.h>\nint main(){pthread_t t;return 0;}' | "
                "gcc -pthread -x c - -o /tmp/pthread_test 2>/dev/null && rm -f /tmp/pthread_test");

        if (system(pthread_test) == 0) {
            printf("✓ pthreads support detected\n");
        } else {
            printf("✗ pthreads support not found\n");
            printf("Cannot create HPC project due to missing pthreads support.\n");
            return 1;
        }

        printf("✓ All HPC requirements satisfied (OpenMP + MPI + pthreads)\n");
    }

    // For Data Science template, validate required libraries
    if (template == TEMPLATE_DATA_SCIENCE) {
        printf("Validating Data Science requirements (GSL + libcsv + gnuplot)...\n");

        // Use configured tool paths when available
        cpb_config_t* cfg = get_global_config();
        const char* pkg = (cfg && strlen(cfg->pkg_config_path) > 0) ? cfg->pkg_config_path : "pkg-config";
        const char* gnu = (cfg && strlen(cfg->gnuplot_path) > 0) ? cfg->gnuplot_path : "gnuplot";

        // Check for GSL using configured pkg-config or fallback
        int gsl_found = 0;
        {
            char cmd[512];
            snprintf(cmd, sizeof(cmd), "%s --exists gsl 2>/dev/null", pkg);
            if (system(cmd) == 0) {
                printf("✓ GSL found via pkg-config (%s)\n", pkg);
                gsl_found = 1;
            } else {
                // Fallback: try compilation test
                char gsl_test[512];
                snprintf(gsl_test, sizeof(gsl_test),
                        "echo '#include <gsl/gsl_statistics.h>\nint main(){return 0;}' | "
                        "gcc -lgsl -lgslcblas -x c - -o /tmp/gsl_test 2>/dev/null && rm -f /tmp/gsl_test");
                if (system(gsl_test) == 0) {
                    printf("✓ GSL found via compilation test\n");
                    gsl_found = 1;
                }
            }
        }

        if (!gsl_found) {
            printf("✗ GSL not found. Configure pkg_config_path or install: brew install gsl (macOS) or apt install libgsl-dev (Ubuntu)\n");
            printf("Cannot create Data Science project due to missing GSL.\n");
            return 1;
        }

        // Check for libcsv using configured pkg-config or fallback
        int csv_found = 0;
        {
            char cmd[512];
            snprintf(cmd, sizeof(cmd), "%s --exists libcsv 2>/dev/null", pkg);
            if (system(cmd) == 0) {
                printf("✓ libcsv found via pkg-config (%s)\n", pkg);
                csv_found = 1;
            } else {
                // Fallback 1: header/library presence in common locations
                const char* inc_candidates[] = { "/opt/homebrew/include/csv.h", "/usr/local/include/csv.h", "/usr/include/csv.h" };
                const char* lib_candidates[] = { "/opt/homebrew/lib/libcsv.dylib", "/opt/homebrew/lib/libcsv.a", "/usr/local/lib/libcsv.dylib", "/usr/local/lib/libcsv.a", "/usr/lib/libcsv.dylib", "/usr/lib/libcsv.a" };
                int header_ok = 0, lib_ok = 0;
                for (size_t i = 0; i < sizeof(inc_candidates)/sizeof(inc_candidates[0]); ++i) {
                    char testcmd[512];
                    snprintf(testcmd, sizeof(testcmd), "test -f %s", inc_candidates[i]);
                    if (system(testcmd) == 0) { header_ok = 1; break; }
                }
                for (size_t i = 0; i < sizeof(lib_candidates)/sizeof(lib_candidates[0]); ++i) {
                    char testcmd[512];
                    snprintf(testcmd, sizeof(testcmd), "test -f %s", lib_candidates[i]);
                    if (system(testcmd) == 0) { lib_ok = 1; break; }
                }
                if (header_ok && lib_ok) {
                    printf("✓ libcsv headers and library found in standard locations\n");
                    csv_found = 1;
                } else {
                    // Fallback 2: try compilation test with common include/lib paths
                    char csv_test[1024];
                    snprintf(csv_test, sizeof(csv_test),
                            "echo '#include <csv.h>\nint main(){return 0;}' | "
                            "gcc -I/opt/homebrew/include -I/usr/local/include -L/opt/homebrew/lib -L/usr/local/lib -lcsv -x c - -o /tmp/csv_test 2>/dev/null && rm -f /tmp/csv_test");
                    if (system(csv_test) == 0) {
                        printf("✓ libcsv found via compilation test with common paths\n");
                        csv_found = 1;
                    }
                }
            }
        }

        if (!csv_found) {
            printf("✗ libcsv not found. Configure pkg_config_path or install: brew install libcsv (macOS) or apt install libcsv-dev (Ubuntu)\n");
            printf("Cannot create Data Science project due to missing libcsv.\n");
            return 1;
        }

        // Check for gnuplot using configured path
        {
            char cmd[512];
            snprintf(cmd, sizeof(cmd), "%s --version > /dev/null 2>&1", gnu);
            if (system(cmd) == 0) {
                printf("✓ gnuplot detected at configured path: %s\n", gnu);
            } else {
                // Fallback to which
                if (system("which gnuplot > /dev/null 2>&1") == 0) {
                    char gnuplot_path[256];
                    FILE *fp = popen("which gnuplot", "r");
                    if (fp && fgets(gnuplot_path, sizeof(gnuplot_path), fp)) {
                        gnuplot_path[strcspn(gnuplot_path, "\n")] = 0;
                        printf("✓ gnuplot found at: %s\n", gnuplot_path);
                        pclose(fp);
                    } else {
                        printf("✓ gnuplot detected\n");
                        if (fp) pclose(fp);
                    }
                } else {
                    printf("✗ gnuplot not found. Configure gnuplot_path or install gnuplot.\n");
                    printf("Cannot create Data Science project due to missing gnuplot.\n");
                    return 1;
                }
            }
        }

        printf("✓ All Data Science requirements satisfied (GSL + libcsv + gnuplot)\n");
    }

    if (template == TEMPLATE_COMPUTER_VISION || template == TEMPLATE_SDL2) {
        if (!validate_sdl2_installation()) {
            printf("Cannot create SDL2/Computer Vision project due to SDL2 requirements.\n");
            return 1;
        }
    }

    if (template == TEMPLATE_SDL3) {
        if (!validate_sdl3_installation()) {
            printf("Cannot create SDL3 project due to SDL3 requirements.\n");
            return 1;
        }
    }

    // Create project directory
    if (create_directory(project_path) != 0) {
        printf("Error: Failed to create project directory\n");
        return 1;
    }

    // Create directory structure
    if (create_directory_structure(project_path) != 0) {
        printf("Error: Failed to create directory structure\n");
        return 1;
    }

    // Generate files
    if (generate_makefile(project_path, template) != 0) {
        printf("Error: Failed to generate Makefile\n");
        return 1;
    }

    if (generate_main_file(project_path, template) != 0) {
        printf("Error: Failed to generate main.c\n");
        return 1;
    }

    if (generate_readme(project_path, project_name, template) != 0) {
        printf("Error: Failed to generate README.md\n");
        return 1;
    }

    // Copy Unity test framework
    if (copy_test_framework(project_path) != 0) {
        printf("Warning: Failed to copy test framework\n");
        // Don't fail the entire project creation for this
    }

    // Copy image processing files if needed
    if (template == TEMPLATE_IMAGE_PROCESSING || template == TEMPLATE_COMPUTER_VISION) {
        if (copy_image_processing_files(project_path) != 0) {
            printf("Error: Failed to copy image processing files\n");
            return 1;
        }
    }

    log_info("Project '%s' created successfully with template '%s'", project_name, template_to_string(template));
    printf("Project '%s' created successfully!\n", project_name);
    printf("Directory structure:\n");
    printf("  %s/\n", project_name);
    printf("  ├── README.md\n");
    printf("  ├── Makefile\n");
    printf("  ├── src/\n");
    printf("  │   └── main.c\n");
    printf("  ├── include/\n");
    printf("  ├── test/\n");
    printf("  └── build/\n");
    printf("\nTo get started:\n");
    printf("  cd %s\n", project_name);
    printf("  make\n");
    printf("  ./build/%s\n", project_name);

    return 0;
}

int create_project_multi(const char *project_name, template_set_t *template_set) {
    if (!template_set || template_set->count == 0) {
        printf("Error: No templates specified\n");
        return 1;
    }

    char project_path[MAX_PATH_LEN];
    snprintf(project_path, sizeof(project_path), "./%s", project_name);

    // Check if project already exists
    if (file_exists(project_path)) {
        printf("Error: Project '%s' already exists\n", project_name);
        return 1;
    }

    // Validate all template requirements
    for (int i = 0; i < template_set->count; i++) {
        template_type_t template = template_set->templates[i];

        if ((template == TEMPLATE_OPENMP || template == TEMPLATE_HPC) &&
            !has_template(template_set, TEMPLATE_HPC)) {
            if (!validate_openmp_compiler()) {
                printf("Cannot create project with OpenMP template due to compiler requirements.\n");
                return 1;
            }
        }

        if ((template == TEMPLATE_MPI || template == TEMPLATE_HPC) &&
            !has_template(template_set, TEMPLATE_HPC)) {
            if (!validate_mpi_compiler()) {
                printf("Cannot create project with MPI template due to compiler requirements.\n");
                return 1;
            }
        }

        if (template == TEMPLATE_HPC) {
            printf("Validating HPC requirements (OpenMP + MPI + pthreads)...\n");

            if (!validate_openmp_compiler() || !validate_mpi_compiler()) {
                return 1;
            }

            // Check for pthreads
            char pthread_test[512];
            snprintf(pthread_test, sizeof(pthread_test),
                    "echo '#include <pthread.h>\nint main(){pthread_t t;return 0;}' | "
                    "gcc -pthread -x c - -o /tmp/pthread_test 2>/dev/null && rm -f /tmp/pthread_test");

            if (system(pthread_test) == 0) {
                printf("✓ pthreads support detected\n");
            } else {
                printf("✗ pthreads support not found\n");
                printf("Cannot create HPC project due to missing pthreads support.\n");
                return 1;
            }
            printf("✓ All HPC requirements satisfied (OpenMP + MPI + pthreads)\n");
        }

        if (template == TEMPLATE_CUDA || template == TEMPLATE_HPC) {
            // CUDA validation would go here
            printf("Note: CUDA template requires NVIDIA CUDA toolkit\n");
        }

        if (template == TEMPLATE_DATA_SCIENCE) {
            printf("Note: Data science template requires GSL and gnuplot\n");
        }

        if ((template == TEMPLATE_COMPUTER_VISION || template == TEMPLATE_SDL2) &&
            !has_template(template_set, TEMPLATE_SDL3)) {
            if (!validate_sdl2_installation()) {
                printf("Cannot create project with SDL2 template due to SDL2 requirements.\n");
                return 1;
            }
        }

        if (template == TEMPLATE_SDL3) {
            if (!validate_sdl3_installation()) {
                printf("Cannot create project with SDL3 template due to SDL3 requirements.\n");
                return 1;
            }
        }
    }

    // Create project directory and structure
    if (create_directory(project_path) != 0) {
        printf("Error: Failed to create project directory\n");
        return 1;
    }

    if (create_directory_structure(project_path) != 0) {
        printf("Error: Failed to create directory structure\n");
        return 1;
    }

    // Generate files based on combined templates
    if (generate_makefile_multi(project_path, project_name, template_set) != 0) {
        printf("Error: Failed to generate Makefile\n");
        return 1;
    }

    if (generate_main_file_multi(project_path, template_set) != 0) {
        printf("Error: Failed to generate main.c\n");
        return 1;
    }

    if (generate_readme_multi(project_path, project_name, template_set) != 0) {
        printf("Error: Failed to generate README.md\n");
        return 1;
    }

    // Copy Unity test framework
    if (copy_test_framework(project_path) != 0) {
        printf("Warning: Failed to copy test framework\n");
    }

    // Copy additional files based on templates
    if (has_template(template_set, TEMPLATE_IMAGE_PROCESSING) ||
        has_template(template_set, TEMPLATE_COMPUTER_VISION)) {
        if (copy_image_processing_files(project_path) != 0) {
            printf("Error: Failed to copy image processing files\n");
            return 1;
        }
    }

    char *template_str = template_set_to_string(template_set);
    printf("Project '%s' created successfully with templates: %s!\n",
           project_name, template_str ? template_str : "basic");

    printf("Directory structure:\n");
    printf("  %s/\n", project_name);
    printf("  ├── README.md\n");
    printf("  ├── Makefile\n");
    printf("  ├── src/\n");
    printf("  │   └── main.c\n");
    printf("  ├── include/\n");
    printf("  ├── test/\n");
    printf("  └── build/\n");
    printf("\nTo get started:\n");
    printf("  cd %s\n", project_name);
    printf("  make\n");
    printf("  ./build/%s\n", project_name);

    if (template_str) free(template_str);
    return 0;
}

int create_directory_structure(const char *project_path) {
    char dir_path[MAX_PATH_LEN];

    // Create src directory
    snprintf(dir_path, sizeof(dir_path), "%s/src", project_path);
    if (create_directory(dir_path) != 0) return 1;

    // Create include directory
    snprintf(dir_path, sizeof(dir_path), "%s/include", project_path);
    if (create_directory(dir_path) != 0) return 1;

    // Create test directory
    snprintf(dir_path, sizeof(dir_path), "%s/test", project_path);
    if (create_directory(dir_path) != 0) return 1;

    // Create build directory
    snprintf(dir_path, sizeof(dir_path), "%s/build", project_path);
    if (create_directory(dir_path) != 0) return 1;

    return 0;
}

int generate_readme(const char *project_path, const char *project_name, template_type_t template) {
    char readme_path[MAX_PATH_LEN];
    char content[2048];
    
    snprintf(readme_path, sizeof(readme_path), "%s/README.md", project_path);
    
    snprintf(content, sizeof(content),
        "# %s\n\n"
        "A C project created with C Project Builder using the '%s' template.\n\n"
        "## Building\n\n"
        "```bash\n"
        "make\n"
        "```\n\n"
        "## Running\n\n"
        "```bash\n"
        "./build/%s\n"
        "```\n\n"
        "## Testing\n\n"
        "```bash\n"
        "make test\n"
        "```\n\n"
        "## Cleaning\n\n"
        "```bash\n"
        "make clean\n"
        "```\n",
        project_name, template_to_string(template), project_name);

    return write_file(readme_path, content);
}
