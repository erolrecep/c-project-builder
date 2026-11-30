/**
 * @file makefile_gen.c
 * @brief Single Unified Makefile Generator (Single-Template, Multi-Template & Update)
 *
 * Architectural guarantees:
 *  - Built with arena-backed RCRE_StrBuilder (zero fixed-buffer overflows)
 *  - .DEFAULT_GOAL := all always builds the main application
 *  - Clean separation: extra_vars -> core rules -> extra_rules
 *  - Per-file test binaries in build/tests/ compiled with ASan + UBSan
 *  - Supports RCRE vendored mode (isolated src/rcre_impl.c compiled once) and
 *    system mode (pkg-config rcre / RCRE_HOME / librcre.a)
 *  - Supports both RCRE test_framework.h (default) and Unity (--test=unity)
 */

#include "cpb.h"

#include <string.h>

static void append_token_unique(RCRE_StrBuilder* sb, const char* token) {
    RCRE_Slice cur = rcre_sb_to_slice(sb);
    RCRE_Slice tok = rcre_slice_from_cstr(token);
    if (rcre_slice_contains(cur, tok)) return;
    if (cur.len > 0) (void)rcre_sb_append_slice(sb, RCRE_STR(" "));
    (void)rcre_sb_append_slice(sb, tok);
}

int generate_project_makefile(const char* project_path, const cpb_project_spec_t* spec) {
    if (!project_path || !spec || spec->name[0] == '\0') return 1;

    RCRE_Arena* arena = rcre_arena_create(64 * 1024);
    if (!arena) return 1;

    cpb_config_t* cfg = get_global_config();
    cpb_rcre_profile_t rcre_profile = cpb_resolve_rcre_profile(spec);
    bool uses_rcre = (rcre_profile != CPB_RCRE_PROFILE_NONE);

    bool has_openmp = has_template(&spec->templates, TEMPLATE_OPENMP);
    bool has_mpi    = has_template(&spec->templates, TEMPLATE_MPI);
    bool has_sdl2   = has_template(&spec->templates, TEMPLATE_SDL2);
    bool has_sdl3   = has_template(&spec->templates, TEMPLATE_SDL3);
    bool has_cuda   = has_template(&spec->templates, TEMPLATE_CUDA);
    bool has_ds     = has_template(&spec->templates, TEMPLATE_DATA_SCIENCE);
    bool has_hpc    = has_template(&spec->templates, TEMPLATE_HPC);

    /* Determine compiler safely in function scope (no dangling pointers) */
    char compiler_buf[MAX_PATH_LEN];
    if (has_mpi) {
        if (!cpb_probe_mpi(compiler_buf, sizeof(compiler_buf))) {
            (void)rcre_cstr_copy_bounded(compiler_buf, sizeof(compiler_buf), RCRE_STR("mpicc"));
        }
    } else if (has_openmp) {
        if (cpb_probe_gcc(compiler_buf, sizeof(compiler_buf), cfg->min_gcc_version) < cfg->min_gcc_version) {
            (void)rcre_cstr_copy_bounded(compiler_buf, sizeof(compiler_buf), RCRE_STR("gcc"));
        }
    } else {
        (void)rcre_cstr_copy_bounded(compiler_buf, sizeof(compiler_buf), RCRE_STR("cc"));
    }

    const char* std_flag = (spec->c_std == CPB_STD_C99) ? "-std=c99" : "-std=c2x";
    const char* pkg_bin  = (cfg->pkg_config_path[0] != '\0') ? cfg->pkg_config_path : "pkg-config";
    const char* gnuplot  = (cfg->gnuplot_path[0] != '\0') ? cfg->gnuplot_path : "gnuplot";

    RCRE_StrBuilder cflags_sb  = rcre_sb_init(arena, 512);
    RCRE_StrBuilder ldflags_sb = rcre_sb_init(arena, 512);
    RCRE_StrBuilder vars_sb    = rcre_sb_init(arena, 4096);
    RCRE_StrBuilder phony_sb   = rcre_sb_init(arena, 256);
    RCRE_StrBuilder rules_sb   = rcre_sb_init(arena, 4096);

    (void)rcre_sb_append_fmt(&cflags_sb, "%s -Wall -Wextra -Wpedantic -O2 -I$(INCDIR)", std_flag);
    if (uses_rcre) {
        append_token_unique(&cflags_sb, "-ffp-contract=off");
        append_token_unique(&ldflags_sb, "-lm");
        append_token_unique(&ldflags_sb, "-lpthread");
    }

    if (has_openmp) {
        append_token_unique(&cflags_sb, "-fopenmp");
        append_token_unique(&ldflags_sb, "-fopenmp");
    }

    if (has_mpi) {
        append_token_unique(&ldflags_sb, "-lm");
        (void)rcre_sb_append_slice(&phony_sb, RCRE_STR(" run-2 run-4"));
        (void)rcre_sb_append_slice(&rules_sb, RCRE_STR(
            "\n# MPI execution helpers\n"
            "run-2: $(TARGET)\n"
            "\tmpirun -np 2 ./$(TARGET)\n\n"
            "run-4: $(TARGET)\n"
            "\tmpirun -np 4 ./$(TARGET)\n"));
    }

    if (uses_rcre && spec->rcre_mode == CPB_RCRE_MODE_SYSTEM) {
        const char* default_prefix = (cfg->rcre_prefix[0] != '\0') ? cfg->rcre_prefix : "/usr/local";
        (void)rcre_sb_append_fmt(&vars_sb,
            "\n# RCRE System Library Configuration (pkg-config rcre or RCRE_HOME)\n"
            "RCRE_HOME ?= %s\n"
            "RCRE_CFLAGS := $(shell %s --cflags rcre 2>/dev/null || echo \"-I$(RCRE_HOME)/include\")\n"
            "RCRE_LIBS := $(shell %s --libs rcre 2>/dev/null || if [ -f \"$(RCRE_HOME)/lib/librcre.a\" ]; then echo \"$(RCRE_HOME)/lib/librcre.a\"; else echo \"-L$(RCRE_HOME)/lib -Wl,-rpath,$(RCRE_HOME)/lib -lrcre\"; fi)\n"
            "CFLAGS += $(RCRE_CFLAGS)\n"
            "LIBS := $(RCRE_LIBS) $(LIBS)\n",
            default_prefix, pkg_bin, pkg_bin);
    }

    if (has_sdl2) {
        (void)rcre_sb_append_fmt(&vars_sb,
            "\n# SDL2 Configuration (pkg-config with Homebrew/system fallback)\n"
            "SDL2_CFLAGS := $(shell %s --cflags sdl2 2>/dev/null || echo \"-I/opt/homebrew/include/SDL2 -I/usr/local/include/SDL2 -I/usr/include/SDL2\")\n"
            "SDL2_LIBS := $(shell %s --libs sdl2 2>/dev/null || echo \"-L/opt/homebrew/lib -L/usr/local/lib -lSDL2\")\n"
            "CFLAGS += $(SDL2_CFLAGS)\n"
            "LIBS += $(SDL2_LIBS)\n",
            pkg_bin, pkg_bin);
        append_token_unique(&ldflags_sb, "-lm");
    }

    if (has_sdl3) {
        (void)rcre_sb_append_fmt(&vars_sb,
            "\n# SDL3 Configuration (pkg-config with Homebrew/system fallback)\n"
            "SDL3_CFLAGS := $(shell %s --cflags sdl3 2>/dev/null || echo \"-I/opt/homebrew/include -I/usr/local/include -I/usr/include\")\n"
            "SDL3_LIBS := $(shell %s --libs sdl3 2>/dev/null || echo \"-L/opt/homebrew/lib -L/usr/local/lib -lSDL3\")\n"
            "CFLAGS += $(SDL3_CFLAGS)\n"
            "LIBS += $(SDL3_LIBS)\n",
            pkg_bin, pkg_bin);
        append_token_unique(&ldflags_sb, "-lm");
    }

    if (has_cuda) {
        (void)rcre_sb_append_slice(&vars_sb, RCRE_STR(
            "\n# NVIDIA CUDA Configuration\n"
            "NVCC ?= nvcc\n"
            "NVCC_FLAGS ?= -O2 -I$(INCDIR)\n"
            "CUDA_SOURCES = $(wildcard $(SRCDIR)/*.cu)\n"
            "CUDA_OBJECTS = $(CUDA_SOURCES:$(SRCDIR)/%.cu=$(BUILDDIR)/%_cu.o)\n"));
    }

    if (has_ds) {
        (void)rcre_sb_append_slice(&phony_sb, RCRE_STR(" plot clean-data"));
        (void)rcre_sb_append_fmt(&rules_sb,
            "\n# Optional Data Science plotting helper (requires gnuplot if invoked)\n"
            "plot:\n"
            "\t@if command -v %s >/dev/null 2>&1; then \\\n"
            "\t\tmkdir -p output; \\\n"
            "\t\tfor gp in *.gp; do [ -f \"$$gp\" ] && %s \"$$gp\"; done; \\\n"
            "\telse \\\n"
            "\t\techo \"Note: gnuplot not found (terminal ANSI plots run directly via 'make run')\"; \\\n"
            "\tfi\n\n"
            "clean-data:\n"
            "\trm -rf data output *.gp\n",
            gnuplot, gnuplot);
    }

    if (has_hpc) {
        (void)rcre_sb_append_slice(&phony_sb, RCRE_STR(" benchmark"));
        (void)rcre_sb_append_slice(&rules_sb, RCRE_STR(
            "\n# HPC Benchmark Target\n"
            "benchmark: $(TARGET)\n"
            "\t@echo '=== HPC Benchmark ==='\n"
            "\t./$(TARGET)\n"));
    }

    RCRE_Slice tlist = template_set_to_slice(arena, &spec->templates);
    RCRE_StrBuilder mf = rcre_sb_init(arena, 12288);

    (void)rcre_sb_append_fmt(&mf,
        "# ==============================================================================\n"
        "# Makefile generated by C Project Builder (CPB) v%s\n"
        "# Project:   %s\n"
        "# Templates: ",
        CPB_VERSION,
        spec->name);
    (void)rcre_sb_append_slice(&mf, tlist);
    (void)rcre_sb_append_fmt(&mf,
        "\n"
        "# RCRE:      %s (profile=%s)\n"
        "# Tests:     %s (ASan + UBSan enabled)\n"
        "# ==============================================================================\n\n"
        ".DEFAULT_GOAL := all\n\n"
        "CC ?= %s\n"
        "SRCDIR = src\n"
        "INCDIR = include\n"
        "TESTDIR = test\n"
        "BUILDDIR = build\n"
        "TEST_BINDIR = $(BUILDDIR)/tests\n\n"
        "CFLAGS = ",
        uses_rcre ? cpb_rcre_mode_to_string(spec->rcre_mode) : "none",
        cpb_rcre_profile_to_string(rcre_profile),
        cpb_test_fw_to_string(spec->test_fw),
        compiler_buf);
    (void)rcre_sb_append_slice(&mf, rcre_sb_to_slice(&cflags_sb));
    (void)rcre_sb_append_slice(&mf, RCRE_STR("\nLIBS = "));
    (void)rcre_sb_append_slice(&mf, rcre_sb_to_slice(&ldflags_sb));
    (void)rcre_sb_append_slice(&mf, RCRE_STR(
        "\nSAN_FLAGS ?= -fsanitize=address,undefined -fno-omit-frame-pointer -g -O1\n\n"
        "# Cross-platform OS adjustments\n"
        "UNAME_S := $(shell uname -s)\n"
        "ifeq ($(UNAME_S),Linux)\n"
        "    CFLAGS += -D_GNU_SOURCE\n"
        "endif\n"));

    /* Optional template variables block (always BEFORE rules!) */
    if (rcre_sb_to_slice(&vars_sb).len > 0) {
        (void)rcre_sb_append_slice(&mf, rcre_sb_to_slice(&vars_sb));
    }

    /* Source, Library & Test discovery */
    (void)rcre_sb_append_fmt(&mf,
        "\n# Application sources and objects\n"
        "C_SOURCES = $(wildcard $(SRCDIR)/*.c)\n"
        "C_OBJECTS = $(C_SOURCES:$(SRCDIR)/%%.c=$(BUILDDIR)/%%.o)\n"
        "%s"
        "MAIN_OBJ = $(BUILDDIR)/main.o\n"
        "LIB_SOURCES = $(filter-out $(SRCDIR)/main.c,$(C_SOURCES))\n"
        "LIB_SAN_OBJECTS = $(LIB_SOURCES:$(SRCDIR)/%%.c=$(TEST_BINDIR)/lib_%%.o)\n"
        "TARGET = $(BUILDDIR)/%s\n\n"
        "# Per-file test executables (isolates each test's main())\n"
        "TEST_SOURCES = $(wildcard $(TESTDIR)/*.c)\n"
        "TEST_BINS = $(TEST_SOURCES:$(TESTDIR)/%%.c=$(TEST_BINDIR)/%%)\n",
        has_cuda ? "OBJECTS = $(C_OBJECTS) $(CUDA_OBJECTS)\n" : "OBJECTS = $(C_OBJECTS)\n",
        spec->name);

    if (spec->test_fw == CPB_TEST_UNITY) {
        (void)rcre_sb_append_slice(&mf, RCRE_STR(
            "UNITY_SRC = $(TESTDIR)/test-framework/unity.c\n"
            "UNITY_OBJ = $(TEST_BINDIR)/unity.o\n"));
    }

    (void)rcre_sb_append_slice(&mf, RCRE_STR("\n.PHONY: all run test sanitize clean help"));
    (void)rcre_sb_append_slice(&mf, rcre_sb_to_slice(&phony_sb));
    (void)rcre_sb_append_slice(&mf, RCRE_STR(
        "\n.PRECIOUS: $(LIB_SAN_OBJECTS)\n\n"
        "all: $(TARGET)\n\n"
        "$(BUILDDIR):\n"
        "\t@mkdir -p $(BUILDDIR)\n\n"
        "$(TEST_BINDIR):\n"
        "\t@mkdir -p $(TEST_BINDIR)\n\n"));

    if (has_cuda) {
        (void)rcre_sb_append_slice(&mf, RCRE_STR(
            "$(TARGET): $(OBJECTS) | $(BUILDDIR)\n"
            "\t$(NVCC) $(OBJECTS) $(LIBS) -o $@\n\n"
            "$(BUILDDIR)/%_cu.o: $(SRCDIR)/%.cu | $(BUILDDIR)\n"
            "\t$(NVCC) $(NVCC_FLAGS) -c $< -o $@\n\n"));
    } else {
        (void)rcre_sb_append_slice(&mf, RCRE_STR(
            "$(TARGET): $(OBJECTS) | $(BUILDDIR)\n"
            "\t$(CC) $(OBJECTS) $(LIBS) -o $@\n\n"));
    }

    (void)rcre_sb_append_slice(&mf, RCRE_STR(
        "$(BUILDDIR)/%.o: $(SRCDIR)/%.c | $(BUILDDIR)\n"
        "\t$(CC) $(CFLAGS) -c $< -o $@\n\n"
        "# Sanitizer-instrumented library objects for test binaries\n"
        "$(TEST_BINDIR)/lib_%.o: $(SRCDIR)/%.c | $(TEST_BINDIR)\n"
        "\t$(CC) $(CFLAGS) $(SAN_FLAGS) -c $< -o $@\n\n"));

    if (spec->test_fw == CPB_TEST_UNITY) {
        (void)rcre_sb_append_slice(&mf, RCRE_STR(
            "$(UNITY_OBJ): $(UNITY_SRC) | $(TEST_BINDIR)\n"
            "\t$(CC) -std=c99 -Wall -Wextra $(SAN_FLAGS) -I$(TESTDIR)/test-framework -c $< -o $@\n\n"
            "$(TEST_BINDIR)/%: $(TESTDIR)/%.c $(LIB_SAN_OBJECTS) $(UNITY_OBJ) | $(TEST_BINDIR)\n"
            "\t$(CC) $(CFLAGS) $(SAN_FLAGS) -I$(TESTDIR)/test-framework $< $(LIB_SAN_OBJECTS) $(UNITY_OBJ) $(LIBS) -o $@\n\n"));
    } else {
        (void)rcre_sb_append_slice(&mf, RCRE_STR(
            "$(TEST_BINDIR)/%: $(TESTDIR)/%.c $(LIB_SAN_OBJECTS) | $(TEST_BINDIR)\n"
            "\t$(CC) $(CFLAGS) $(SAN_FLAGS) -I$(TESTDIR)/test-framework $< $(LIB_SAN_OBJECTS) $(LIBS) -o $@\n\n"));
    }

    (void)rcre_sb_append_slice(&mf, RCRE_STR(
        "test: $(TEST_BINS)\n"
        "\t@if [ -z \"$(TEST_BINS)\" ]; then \\\n"
        "\t\techo \"No test files found in $(TESTDIR)/. Add one with: cpb add test-file <name>\"; \\\n"
        "\telse \\\n"
        "\t\tfor bin in $(TEST_BINS); do \\\n"
        "\t\t\techo \"==> Running $$bin\"; \\\n"
        "\t\t\t\"./$$bin\" || exit 1; \\\n"
        "\t\tdone; \\\n"
        "\tfi\n\n"
        "sanitize: test\n\n"
        "run: $(TARGET)\n"
        "\t./$(TARGET)\n\n"
        "clean:\n"
        "\trm -rf $(BUILDDIR)\n\n"
        "help:\n"
        "\t@echo \"Available targets: all, run, test, sanitize, clean, help\"\n"));

    if (rcre_sb_to_slice(&rules_sb).len > 0) {
        (void)rcre_sb_append_slice(&mf, rcre_sb_to_slice(&rules_sb));
    }

    RCRE_STRBUF_STACK(out_path, MAX_PATH_LEN);
    int rc = 1;
    if (rcre_strbuf_fmt(&out_path, "%s/Makefile", project_path)) {
        rc = cpb_write_file(rcre_strbuf_cstr(&out_path), rcre_sb_to_slice(&mf));
    }

    rcre_arena_destroy(arena);
    return rc;
}
