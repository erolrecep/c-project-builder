/**
 * @file registry.c
 * @brief Declarative Template Registry, Compatibility Rules & .cpb.ini Manifest
 */

#include "cpb.h"

#include <string.h>

static const cpb_template_meta_t k_template_registry[TEMPLATE_COUNT] = {
    [TEMPLATE_BASIC] = {
        .id = TEMPLATE_BASIC,
        .name = "basic",
        .summary = "Minimal ISO C23 (or --std=c99) project with clean Makefile & tests",
        .template_file = "templates/basic_main.c",
        .dest_main = "src/main.c",
        .uses_rcre = false,
        .min_profile = CPB_RCRE_PROFILE_NONE,
    },
    [TEMPLATE_RCRE] = {
        .id = TEMPLATE_RCRE,
        .name = "rcre",
        .summary = "RCRE Core C23 engine (RCRE_Arena, 8D Tensors, SIMD HAL, rcre_str.h)",
        .template_file = "templates/rcre_main.c",
        .dest_main = "src/main.c",
        .uses_rcre = true,
        .min_profile = CPB_RCRE_PROFILE_CORE,
    },
    [TEMPLATE_DATA_SCIENCE] = {
        .id = TEMPLATE_DATA_SCIENCE,
        .name = "data-science",
        .summary = "Zero-dep RCRE Data Science (SIMD CSV, DataFrame, Welford/PCA, ANSI vis)",
        .template_file = "templates/data_science_main.c",
        .dest_main = "src/main.c",
        .uses_rcre = true,
        .min_profile = CPB_RCRE_PROFILE_DS,
    },
    [TEMPLATE_IMAGE_PROCESSING] = {
        .id = TEMPLATE_IMAGE_PROCESSING,
        .name = "image-processing",
        .summary = "Zero-dep RCRE Image Processing (PNG/BMP/PPM codecs, grayscale, Sobel, resize)",
        .template_file = "templates/image_processing_main.c",
        .dest_main = "src/main.c",
        .uses_rcre = true,
        .min_profile = CPB_RCRE_PROFILE_CV,
    },
    [TEMPLATE_COMPUTER_VISION] = {
        .id = TEMPLATE_COMPUTER_VISION,
        .name = "computer-vision",
        .summary = "Zero-dep RCRE Computer Vision (FAST-9/ORB features, convolutions, homography)",
        .template_file = "templates/computer_vision_main.c",
        .dest_main = "src/main.c",
        .uses_rcre = true,
        .min_profile = CPB_RCRE_PROFILE_CV,
    },
    [TEMPLATE_NLP] = {
        .id = TEMPLATE_NLP,
        .name = "nlp",
        .summary = "Zero-malloc RCRE NLP (BM25 search, TF-IDF CSR, Aho-Corasick, Myers64)",
        .template_file = "templates/nlp_main.c",
        .dest_main = "src/main.c",
        .uses_rcre = true,
        .min_profile = CPB_RCRE_PROFILE_FULL,
    },
    [TEMPLATE_HPC] = {
        .id = TEMPLATE_HPC,
        .name = "hpc",
        .summary = "RCRE HPC (ThreadPool, MPI loopback/real shim, GPU CPU/CUDA/Metal, FFT/Krylov)",
        .template_file = "templates/hpc_main.c",
        .dest_main = "src/main.c",
        .uses_rcre = true,
        .min_profile = CPB_RCRE_PROFILE_FULL,
    },
    [TEMPLATE_OPENMP] = {
        .id = TEMPLATE_OPENMP,
        .name = "openmp",
        .summary = "Classic OpenMP shared-memory parallel C template",
        .template_file = "templates/openmp_main.c",
        .dest_main = "src/main.c",
        .uses_rcre = false,
        .min_profile = CPB_RCRE_PROFILE_NONE,
        .requires_openmp = true,
    },
    [TEMPLATE_MPI] = {
        .id = TEMPLATE_MPI,
        .name = "mpi",
        .summary = "Classic MPI distributed-memory C template (mpicc / mpirun)",
        .template_file = "templates/mpi_main.c",
        .dest_main = "src/main.c",
        .uses_rcre = false,
        .min_profile = CPB_RCRE_PROFILE_NONE,
        .requires_mpi = true,
    },
    [TEMPLATE_SDL2] = {
        .id = TEMPLATE_SDL2,
        .name = "sdl2",
        .summary = "SDL2 graphics and interactive rendering template",
        .template_file = "templates/sdl2_main.c",
        .dest_main = "src/main.c",
        .uses_rcre = false,
        .min_profile = CPB_RCRE_PROFILE_NONE,
        .requires_sdl2 = true,
    },
    [TEMPLATE_SDL3] = {
        .id = TEMPLATE_SDL3,
        .name = "sdl3",
        .summary = "SDL3 next-generation graphics template (pkg-config sdl3)",
        .template_file = "templates/sdl3_main.c",
        .dest_main = "src/main.c",
        .uses_rcre = false,
        .min_profile = CPB_RCRE_PROFILE_NONE,
        .requires_sdl3 = true,
    },
    [TEMPLATE_CUDA] = {
        .id = TEMPLATE_CUDA,
        .name = "cuda",
        .summary = "NVIDIA CUDA GPU kernel template (src/main.cu + nvcc)",
        .template_file = "templates/cuda_main.cu",
        .dest_main = "src/main.cu",
        .uses_rcre = false,
        .min_profile = CPB_RCRE_PROFILE_NONE,
        .requires_cuda = true,
    },
};

const cpb_template_meta_t* cpb_get_template_meta(template_type_t t) {
    if (t < 0 || t >= TEMPLATE_COUNT) return nullptr;
    return &k_template_registry[t];
}

template_type_t parse_template(const char* template_str) {
    if (!template_str) return TEMPLATE_UNKNOWN;
    RCRE_Slice s = rcre_slice_trim_left_ascii(rcre_slice_trim_right_ascii(rcre_slice_from_cstr(template_str)));
    for (int i = 0; i < TEMPLATE_COUNT; i++) {
        if (rcre_slice_eq(s, rcre_slice_from_cstr(k_template_registry[i].name))) {
            return (template_type_t)i;
        }
    }
    return TEMPLATE_UNKNOWN;
}

const char* template_to_string(template_type_t t) {
    const cpb_template_meta_t* m = cpb_get_template_meta(t);
    return m ? m->name : "unknown";
}

bool has_template(const template_set_t* set, template_type_t t) {
    if (!set) return false;
    for (int i = 0; i < set->count; i++) {
        if (set->templates[i] == t) return true;
    }
    return false;
}

int parse_template_list(const char* template_str, template_set_t* out_set) {
    if (!template_str || !out_set) return 1;
    out_set->count = 0;

    RCRE_SplitIter it = rcre_split_byte_init(rcre_slice_from_cstr(template_str), ',');
    RCRE_Slice tok = {0};
    while (rcre_split_next(&it, &tok)) {
        tok = rcre_slice_trim_left_ascii(rcre_slice_trim_right_ascii(tok));
        if (tok.len == 0) {
            printf("Error: Empty template name in list '%s'\n", template_str);
            return 1;
        }

        RCRE_STRBUF_STACK(tok_buf, 64);
        if (!rcre_strbuf_copy(&tok_buf, tok)) {
            printf("Error: Template name too long\n");
            return 1;
        }

        template_type_t t = parse_template(rcre_strbuf_cstr(&tok_buf));
        if (t == TEMPLATE_UNKNOWN) {
            printf("Error: Unknown template '%s'\n", rcre_strbuf_cstr(&tok_buf));
            printf("Run 'cpb templates' to list all available templates.\n");
            return 1;
        }

        if (!has_template(out_set, t)) {
            if (out_set->count >= MAX_TEMPLATES) {
                printf("Error: Too many templates specified (max %d)\n", MAX_TEMPLATES);
                return 1;
            }
            out_set->templates[out_set->count++] = t;
        }
    }

    return out_set->count > 0 ? 0 : 1;
}

int validate_template_compatibility(const template_set_t* set, cpb_c_std_t c_std) {
    if (!set || set->count <= 0) {
        printf("Error: At least one template must be specified\n");
        return 1;
    }

    if (has_template(set, TEMPLATE_SDL2) && has_template(set, TEMPLATE_SDL3)) {
        printf("Error: SDL2 and SDL3 templates cannot be combined in the same project\n");
        return 1;
    }

    bool any_rcre = false;
    for (int i = 0; i < set->count; i++) {
        const cpb_template_meta_t* m = cpb_get_template_meta(set->templates[i]);
        if (m && m->uses_rcre) any_rcre = true;
    }

    if (any_rcre && c_std == CPB_STD_C99) {
        printf("Error: RCRE-powered templates require ISO C23 (-std=c2x) and cannot use --std=c99\n");
        return 1;
    }

    if (has_template(set, TEMPLATE_CUDA) && set->count > 1) {
        printf("Note: Combining CUDA (.cu) with C templates compiles .cu via nvcc and .c via CC\n");
    }

    return 0;
}

template_type_t cpb_select_primary_template(const template_set_t* set) {
    if (!set || set->count <= 0) return TEMPLATE_BASIC;
    if (has_template(set, TEMPLATE_HPC)) return TEMPLATE_HPC;
    return set->templates[0];
}

cpb_rcre_profile_t cpb_resolve_rcre_profile(const cpb_project_spec_t* spec) {
    if (!spec) return CPB_RCRE_PROFILE_NONE;

    bool needs_core = false;
    bool needs_cv = false;
    bool needs_ds = false;
    bool needs_full = false;

    for (int i = 0; i < spec->templates.count; i++) {
        const cpb_template_meta_t* m = cpb_get_template_meta(spec->templates.templates[i]);
        if (!m || !m->uses_rcre) continue;
        switch (m->min_profile) {
            case CPB_RCRE_PROFILE_CORE: needs_core = true; break;
            case CPB_RCRE_PROFILE_CV:   needs_cv = true; break;
            case CPB_RCRE_PROFILE_DS:   needs_ds = true; break;
            case CPB_RCRE_PROFILE_FULL: needs_full = true; break;
            default: break;
        }
    }

    cpb_rcre_profile_t min_needed = CPB_RCRE_PROFILE_NONE;
    if (needs_full || (needs_cv && needs_ds)) {
        min_needed = CPB_RCRE_PROFILE_FULL;
    } else if (needs_ds) {
        min_needed = CPB_RCRE_PROFILE_DS;
    } else if (needs_cv) {
        min_needed = CPB_RCRE_PROFILE_CV;
    } else if (needs_core) {
        min_needed = CPB_RCRE_PROFILE_CORE;
    }

    if (spec->profile_explicit && spec->rcre_profile != CPB_RCRE_PROFILE_NONE) {
        /* Never downgrade below the minimum required by selected templates */
        if (spec->rcre_profile == CPB_RCRE_PROFILE_FULL) return CPB_RCRE_PROFILE_FULL;
        if (min_needed == CPB_RCRE_PROFILE_NONE) return spec->rcre_profile;
        if (min_needed == CPB_RCRE_PROFILE_CORE) return spec->rcre_profile;
        if (spec->rcre_profile == min_needed) return spec->rcre_profile;
        return CPB_RCRE_PROFILE_FULL;
    }

    return min_needed;
}

const char* cpb_rcre_profile_to_string(cpb_rcre_profile_t p) {
    switch (p) {
        case CPB_RCRE_PROFILE_NONE: return "none";
        case CPB_RCRE_PROFILE_CORE: return "core";
        case CPB_RCRE_PROFILE_CV:   return "cv";
        case CPB_RCRE_PROFILE_DS:   return "ds";
        case CPB_RCRE_PROFILE_FULL: return "full";
        default:                    return "none";
    }
}

cpb_rcre_profile_t cpb_parse_rcre_profile(const char* s) {
    if (!s) return CPB_RCRE_PROFILE_NONE;
    RCRE_Slice v = rcre_slice_from_cstr(s);
    if (rcre_slice_eq(v, RCRE_STR("core"))) return CPB_RCRE_PROFILE_CORE;
    if (rcre_slice_eq(v, RCRE_STR("cv")))   return CPB_RCRE_PROFILE_CV;
    if (rcre_slice_eq(v, RCRE_STR("ds")))   return CPB_RCRE_PROFILE_DS;
    if (rcre_slice_eq(v, RCRE_STR("full"))) return CPB_RCRE_PROFILE_FULL;
    return CPB_RCRE_PROFILE_NONE;
}

const char* cpb_rcre_profile_header_name(cpb_rcre_profile_t p) {
    switch (p) {
        case CPB_RCRE_PROFILE_CORE: return "rcre_core.h";
        case CPB_RCRE_PROFILE_CV:   return "rcre_cv.h";
        case CPB_RCRE_PROFILE_DS:   return "rcre_ds.h";
        case CPB_RCRE_PROFILE_FULL: return "rcre.h";
        default:                    return nullptr;
    }
}

const char* cpb_rcre_mode_to_string(cpb_rcre_mode_t m) {
    return (m == CPB_RCRE_MODE_SYSTEM) ? "system" : "vendored";
}

const char* cpb_test_fw_to_string(cpb_test_fw_t fw) {
    return (fw == CPB_TEST_UNITY) ? "unity" : "rcre";
}

const char* cpb_c_std_to_string(cpb_c_std_t std) {
    return (std == CPB_STD_C99) ? "c99" : "c23";
}

RCRE_Slice template_set_to_slice(RCRE_Arena* arena, const template_set_t* set) {
    if (!arena || !set || set->count <= 0) {
        return RCRE_STR("basic");
    }
    RCRE_StrBuilder sb = rcre_sb_init(arena, 256);
    for (int i = 0; i < set->count; i++) {
        if (i > 0) (void)rcre_sb_append_slice(&sb, RCRE_STR(","));
        (void)rcre_sb_append_slice(&sb, rcre_slice_from_cstr(template_to_string(set->templates[i])));
    }
    return rcre_sb_to_slice(&sb);
}

/* ========================================================================= */
/* .cpb.ini Project Manifest                                                 */
/* ========================================================================= */

int cpb_write_manifest(const char* project_path, const cpb_project_spec_t* spec) {
    if (!project_path || !spec) return 1;

    RCRE_Arena* arena = rcre_arena_create(16 * 1024);
    if (!arena) return 1;

    RCRE_STRBUF_STACK(manifest_path, MAX_PATH_LEN);
    if (!rcre_strbuf_fmt(&manifest_path, "%s/.cpb.ini", project_path)) {
        rcre_arena_destroy(arena);
        return 1;
    }

    RCRE_Slice tlist = template_set_to_slice(arena, &spec->templates);
    cpb_rcre_profile_t resolved_profile = cpb_resolve_rcre_profile(spec);

    RCRE_StrBuilder sb = rcre_sb_init(arena, 1024);
    (void)rcre_sb_append_slice(&sb, RCRE_STR("# C Project Builder Project Manifest (do not delete)\n"));
    (void)rcre_sb_append_fmt(&sb, "cpb_version=%s\n", CPB_VERSION);
    (void)rcre_sb_append_fmt(&sb, "name=%s\n", spec->name);
    (void)rcre_sb_append_slice(&sb, RCRE_STR("templates="));
    (void)rcre_sb_append_slice(&sb, tlist);
    (void)rcre_sb_append_slice(&sb, RCRE_STR("\n"));
    (void)rcre_sb_append_fmt(&sb, "rcre_mode=%s\n", cpb_rcre_mode_to_string(spec->rcre_mode));
    (void)rcre_sb_append_fmt(&sb, "rcre_profile=%s\n", cpb_rcre_profile_to_string(resolved_profile));
    (void)rcre_sb_append_fmt(&sb, "test_fw=%s\n", cpb_test_fw_to_string(spec->test_fw));
    (void)rcre_sb_append_fmt(&sb, "c_std=%s\n", cpb_c_std_to_string(spec->c_std));

    int rc = cpb_write_file(rcre_strbuf_cstr(&manifest_path), rcre_sb_to_slice(&sb));
    rcre_arena_destroy(arena);
    return rc;
}

int cpb_read_manifest(const char* project_path, cpb_project_spec_t* out_spec) {
    if (!project_path || !out_spec) return 1;
    memset(out_spec, 0, sizeof(*out_spec));
    out_spec->rcre_mode = CPB_RCRE_MODE_VENDORED;
    out_spec->rcre_profile = CPB_RCRE_PROFILE_NONE;
    out_spec->test_fw = CPB_TEST_RCRE;
    out_spec->c_std = CPB_STD_C23;

    RCRE_STRBUF_STACK(manifest_path, MAX_PATH_LEN);
    if (!rcre_strbuf_fmt(&manifest_path, "%s/.cpb.ini", project_path)) {
        return 1;
    }

    RCRE_Arena* arena = rcre_arena_create(32 * 1024);
    if (!arena) return 1;

    RCRE_Slice content = {0};
    if (cpb_read_file(arena, rcre_strbuf_cstr(&manifest_path), &content) != 0) {
        rcre_arena_destroy(arena);
        return 1;
    }

    RCRE_Slice cursor = content;
    RCRE_Slice line = {0};
    while (rcre_split_line_next(&cursor, &line)) {
        line = rcre_slice_trim_left_ascii(rcre_slice_trim_right_ascii(line));
        if (line.len == 0 || line.data[0] == '#') continue;

        size_t eq = rcre_slice_find(line, RCRE_STR("="));
        if (eq == RCRE_NPOS || eq == 0) continue;

        RCRE_Slice key = rcre_slice_trim_right_ascii(rcre_slice_sub(line, 0, eq));
        RCRE_Slice val = rcre_slice_trim_left_ascii(rcre_slice_sub(line, eq + 1, line.len));

        RCRE_STRBUF_STACK(val_buf, MAX_CONFIG_VALUE_LEN);
        if (!rcre_strbuf_copy(&val_buf, val)) continue;

        if (rcre_slice_eq(key, RCRE_STR("name"))) {
            (void)rcre_cstr_copy_bounded(out_spec->name, sizeof(out_spec->name), val);
        } else if (rcre_slice_eq(key, RCRE_STR("templates"))) {
            (void)parse_template_list(rcre_strbuf_cstr(&val_buf), &out_spec->templates);
        } else if (rcre_slice_eq(key, RCRE_STR("rcre_mode"))) {
            out_spec->rcre_mode = rcre_slice_eq(val, RCRE_STR("system"))
                                      ? CPB_RCRE_MODE_SYSTEM
                                      : CPB_RCRE_MODE_VENDORED;
        } else if (rcre_slice_eq(key, RCRE_STR("rcre_profile"))) {
            out_spec->rcre_profile = cpb_parse_rcre_profile(rcre_strbuf_cstr(&val_buf));
            out_spec->profile_explicit = (out_spec->rcre_profile != CPB_RCRE_PROFILE_NONE);
        } else if (rcre_slice_eq(key, RCRE_STR("test_fw"))) {
            out_spec->test_fw = rcre_slice_eq(val, RCRE_STR("unity"))
                                    ? CPB_TEST_UNITY
                                    : CPB_TEST_RCRE;
        } else if (rcre_slice_eq(key, RCRE_STR("c_std"))) {
            out_spec->c_std = rcre_slice_eq(val, RCRE_STR("c99"))
                                  ? CPB_STD_C99
                                  : CPB_STD_C23;
        }
    }

    rcre_arena_destroy(arena);
    return (out_spec->name[0] != '\0' && out_spec->templates.count > 0) ? 0 : 1;
}
