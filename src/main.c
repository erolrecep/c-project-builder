/**
 * @file main.c
 * @brief C Project Builder (CPB) v2.0 — Main Entry Point (RCRE-Powered ISO C23)
 *
 * License: GNU AGPL-3.0 / Commercial
 */

#include "cpb.h"

#include <string.h>

int main(int argc, char* argv[]) {
    rcre_hal_init();
    if (argc > 0 && argv[0]) {
        cpb_set_argv0(argv[0]);
    }

    /* Load config first so verbose_output applies immediately */
    (void)get_global_config();
    (void)init_logging();

    log_info("CPB v%s invoked with %d argument(s)", CPB_VERSION, argc);

    if (argc < 2) {
        print_help();
        cleanup_logging();
        return 1;
    }

    int result = 0;
    if (strcmp(argv[1], "create") == 0) {
        result = handle_create_command(argc, argv);
    } else if (strcmp(argv[1], "add") == 0) {
        result = handle_add_command(argc, argv);
    } else if (strcmp(argv[1], "run") == 0) {
        result = handle_run_command(argc, argv);
    } else if (strcmp(argv[1], "clean") == 0) {
        result = handle_clean_command(argc, argv);
    } else if (strcmp(argv[1], "update") == 0) {
        result = handle_update_command(argc, argv);
    } else if (strcmp(argv[1], "config") == 0) {
        result = handle_config_command(argc, argv);
    } else if (strcmp(argv[1], "templates") == 0) {
        print_templates_catalog();
        result = 0;
    } else if (strcmp(argv[1], "version") == 0 || strcmp(argv[1], "--version") == 0) {
        printf("C Project Builder (CPB) v%s (RCRE-powered, AGPL-3.0 / Commercial)\n", CPB_VERSION);
        result = 0;
    } else if (strcmp(argv[1], "help") == 0 || strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        print_help();
        result = 0;
    } else {
        log_error("Unknown command: %s", argv[1]);
        printf("Error: Unknown command '%s'\n\n", argv[1]);
        print_help();
        result = 1;
    }

    log_info("Command '%s' completed with exit code %d", argv[1], result);
    cleanup_logging();
    return result;
}

void print_help(void) {
    printf("C Project Builder (CPB) v%s — RCRE-Powered C23 Project Generator\n", CPB_VERSION);
    printf("License: GNU AGPL-3.0 / Commercial\n\n");
    printf("Usage: cpb <command> [options]\n\n");
    printf("Commands:\n");
    printf("  create <name> [options]        Create a new C project\n");
    printf("  add library <name>             Add a library module (include/<name>.h + src/<name>.c)\n");
    printf("  add test-file <name> [opts]    Add a unit test file (--for=<lib>, --test=rcre|unity)\n");
    printf("  update makefile                Regenerate Makefile preserving .cpb.ini templates & flags\n");
    printf("  run                            Build and execute the current project (make run)\n");
    printf("  clean                          Clean build artifacts (make clean)\n");
    printf("  templates                      List all available templates and RCRE profiles\n");
    printf("  config <subcommand>            Manage config (show, init, set, get, path, log)\n");
    printf("  version                        Show CPB version\n");
    printf("  help                           Show this help message\n\n");
    printf("Create Options:\n");
    printf("  --template=<t1>[,<t2>,...]     Template(s) to combine (alias: --templates=...)\n");
    printf("  --rcre=vendored|system         Vendor profile header + src/rcre_impl.c (default)\n");
    printf("                                 or link installed librcre via pkg-config/RCRE_HOME\n");
    printf("  --profile=core|cv|ds|full      Override RCRE single-header profile size\n");
    printf("  --test=rcre|unity              Test library: RCRE test_framework.h (default) or Unity\n");
    printf("  --std=c23|c99                  C standard (default: c23; c99 for non-RCRE templates)\n\n");
    printf("Available Templates:\n");
    printf("  %-18s %-10s %s\n", "Template", "RCRE", "Description");
    printf("  %-18s %-10s %s\n", "------------------", "----------", "------------------------------------------------------------");
    for (int i = 0; i < TEMPLATE_COUNT; i++) {
        const cpb_template_meta_t* m = cpb_get_template_meta((template_type_t)i);
        if (!m) continue;
        printf("  %-18s %-10s %s\n",
               m->name,
               m->uses_rcre ? cpb_rcre_profile_to_string(m->min_profile) : "none",
               m->summary);
    }
    printf("\nExamples:\n");
    printf("  cpb create MyRcreApp --template=rcre\n");
    printf("  cpb create MyAnalytics --template=data-science\n");
    printf("  cpb create VisionLab --template=image-processing --rcre=vendored\n");
    printf("  cpb create HybridDSCV --template=data-science,image-processing --rcre=system\n");
    printf("  cpb create LegacyApp --template=basic --std=c99 --test=unity\n");
    printf("  cpb create SearchApp --template=nlp\n");
    printf("  cpb create ComputeApp --template=hpc\n");
}
