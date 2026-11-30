/**
 * @file project_mgmt.c
 * @brief Cross-Platform Project Management (run, clean, manifest-preserving update)
 *
 * Zero system() calls: uses fork/execvp for make invocations and POSIX opendir
 * via cpb_count_c_files().
 */

#include "cpb.h"

#include <sys/wait.h>
#include <unistd.h>

static int run_make_target(const char* target) {
    pid_t pid = fork();
    if (pid < 0) return 1;
    if (pid == 0) {
        if (target && target[0] != '\0') {
            const char* argv[] = {"make", target, nullptr};
            execvp("make", (char* const*)argv);
        } else {
            const char* argv[] = {"make", nullptr};
            execvp("make", (char* const*)argv);
        }
        _exit(127);
    }
    int status = 0;
    if (waitpid(pid, &status, 0) < 0) return 1;
    return (WIFEXITED(status) && WEXITSTATUS(status) == 0) ? 0 : 1;
}

int run_project(void) {
    if (!cpb_is_regular_file("Makefile")) {
        printf("Error: Not in a CPB project directory (no Makefile found)\n");
        return 1;
    }
    return run_make_target("run");
}

int clean_project(void) {
    if (!cpb_is_regular_file("Makefile")) {
        printf("Error: Not in a CPB project directory (no Makefile found)\n");
        return 1;
    }
    return run_make_target("clean");
}

int update_makefile(void) {
    if (!cpb_is_regular_file("Makefile")) {
        printf("Error: Not in a CPB project directory (no Makefile found)\n");
        return 1;
    }

    cpb_project_spec_t spec;
    bool has_manifest = (cpb_read_manifest(".", &spec) == 0);

    if (!has_manifest) {
        printf("Warning: No .cpb.ini manifest found (legacy CPB project); inferring basic C23 layout.\n");
        char cwd[MAX_PATH_LEN];
        if (!getcwd(cwd, sizeof(cwd))) return 1;
        RCRE_Slice base = rcre_path_basename(rcre_slice_from_cstr(cwd));
        (void)rcre_cstr_copy_bounded(spec.name, sizeof(spec.name), base);
        spec.templates.templates[0] = cpb_is_regular_file("include/rcre.h") ? TEMPLATE_RCRE : TEMPLATE_BASIC;
        spec.templates.count = 1;
        spec.rcre_mode = CPB_RCRE_MODE_VENDORED;
        spec.rcre_profile = cpb_is_regular_file("include/rcre.h") ? CPB_RCRE_PROFILE_FULL : CPB_RCRE_PROFILE_NONE;
        spec.profile_explicit = false;
        spec.test_fw = (cpb_is_regular_file("test/test-framework/unity.h") &&
                        !cpb_is_regular_file("test/test-framework/test_framework.h"))
                           ? CPB_TEST_UNITY
                           : CPB_TEST_RCRE;
        spec.c_std = CPB_STD_C23;
    }

    int src_count = cpb_count_c_files("src", false);
    int test_count = cpb_count_c_files("test", true);

    printf("Project analysis (%s):\n", spec.name);
    printf("  Sources:        %d\n", src_count);
    printf("  Test files:     %d\n", test_count);
    printf("  Test framework: %s\n", cpb_test_fw_to_string(spec.test_fw));
    printf("  Manifest:       %s\n", has_manifest ? ".cpb.ini (all template flags preserved)" : "inferred");

    if (cpb_copy_file("Makefile", "Makefile.backup") != 0) {
        printf("Warning: Could not create Makefile.backup\n");
    }

    if (generate_project_makefile(".", &spec) != 0) {
        printf("Error: Failed to regenerate Makefile (restoring backup)\n");
        (void)cpb_copy_file("Makefile.backup", "Makefile");
        return 1;
    }

    if (!has_manifest) {
        (void)cpb_write_manifest(".", &spec);
    }

    printf("✓ Makefile regenerated successfully (backup saved to Makefile.backup)\n");
    return 0;
}
