#include "cpb.h"

int run_project(void) {
    // Check if we're in a CPB project
    if (!file_exists("Makefile")) {
        printf("Error: Not in a CPB project directory (no Makefile found)\n");
        return 1;
    }
    
    printf("Building and running project...\n");
    
    // Build the project first
    int build_result = system("make");
    if (build_result != 0) {
        printf("Error: Build failed\n");
        return 1;
    }
    
    // Find the executable in build directory
    // For now, assume it's the first executable found
    system("find build -type f -executable -exec {} \\;");
    
    return 0;
}

int clean_project(void) {
    // Check if we're in a CPB project
    if (!file_exists("Makefile")) {
        printf("Error: Not in a CPB project directory (no Makefile found)\n");
        return 1;
    }
    
    printf("Cleaning project...\n");
    
    int result = system("make clean");
    if (result == 0) {
        printf("Project cleaned successfully\n");
    } else {
        printf("Error: Clean failed\n");
    }
    
    return result;
}

int update_makefile(void) {
    // Check if we're in a CPB project
    if (!file_exists("Makefile")) {
        printf("Error: Not in a CPB project directory (no Makefile found)\n");
        return 1;
    }

    printf("🔄 Analyzing project structure and updating Makefile...\n");

    // Get current directory name as project name
    char cwd[MAX_PATH_LEN];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        perror("getcwd");
        return 1;
    }

    const char *project_name = strrchr(cwd, '/');
    if (project_name) {
        project_name++; // Skip the '/'
    } else {
        project_name = cwd;
    }

    // Analyze project structure
    printf("📁 Scanning project structure...\n");

    // Count source files
    int src_count = 0;
    int test_count = 0;
    int lib_count = 0;
    bool has_unity = false;

    // Check source files
    system("find src -name '*.c' 2>/dev/null | wc -l > /tmp/src_count");
    FILE *f = fopen("/tmp/src_count", "r");
    if (f) {
        fscanf(f, "%d", &src_count);
        fclose(f);
        unlink("/tmp/src_count");
    }

    // Check test files
    system("find test -name '*.c' -not -path '*/test-framework/*' 2>/dev/null | wc -l > /tmp/test_count");
    f = fopen("/tmp/test_count", "r");
    if (f) {
        fscanf(f, "%d", &test_count);
        fclose(f);
        unlink("/tmp/test_count");
    }

    // Check for Unity framework
    has_unity = file_exists("test/test-framework/unity.c");

    // Count library files (exclude main.c)
    lib_count = src_count - (file_exists("src/main.c") ? 1 : 0);

    printf("📊 Project analysis:\n");
    printf("  • Source files: %d\n", src_count);
    printf("  • Library files: %d\n", lib_count);
    printf("  • Test files: %d\n", test_count);
    printf("  • Unity framework: %s\n", has_unity ? "✅ Present" : "❌ Missing");

    // Backup existing Makefile
    printf("💾 Creating backup: Makefile.backup\n");
    system("cp Makefile Makefile.backup");

    // Generate enhanced Makefile based on project structure
    if (generate_enhanced_makefile(project_name, lib_count > 0, test_count > 0, has_unity) == 0) {
        printf("✅ Makefile updated successfully!\n");
        printf("📄 Backup saved as Makefile.backup\n");

        if (lib_count > 0 || test_count > 0) {
            printf("\n💡 Enhanced features added:\n");
            if (lib_count > 0) {
                printf("  • Library compilation support\n");
                printf("  • Separate main.o from library objects\n");
            }
            if (test_count > 0) {
                printf("  • Test compilation with library linking\n");
            }
            if (has_unity) {
                printf("  • Unity test framework integration\n");
            }
        }

        printf("\n🚀 Try these commands:\n");
        printf("  make        # Build the project\n");
        if (test_count > 0) {
            printf("  make test   # Run all tests\n");
        }
        printf("  make clean  # Clean build files\n");

        return 0;
    } else {
        printf("❌ Error: Failed to update Makefile\n");
        // Restore backup
        system("mv Makefile.backup Makefile");
        return 1;
    }
}
