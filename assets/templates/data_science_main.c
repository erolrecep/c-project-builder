/**
 * @file main.c
 * @brief RCRE Zero-Dependency Data Science Starter (ISO C23)
 *
 * End-to-end pipeline with zero external libraries:
 *  1. Deterministic PCG64 synthetic correlated 3D dataset
 *  2. CSV export + high-speed SIMD CSV round-trip ingestion into RCRE_DataFrame
 *  3. Single-pass Welford descriptive statistics, Pearson correlation & PCA
 *  4. Terminal ANSI correlation heatmap, histogram, and boxplot
 */

#define RCRE_BAN_UNSAFE_CSTR
#include "rcre.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

#define NUM_SAMPLES 250

static double box_muller(RCRE_RNG* rng) {
    double u1 = rcre_rng_pcg_next_f64(rng);
    double u2 = rcre_rng_pcg_next_f64(rng);
    if (u1 < 1e-12) u1 = 1e-12;
    return sqrt(-2.0 * log(u1)) * cos(6.28318530717958647692 * u2);
}

static int write_synthetic_csv(const char* filepath, size_t n) {
    (void)mkdir("data", 0755);
    FILE* f = fopen(filepath, "w");
    if (!f) return 1;

    RCRE_RNG rng;
    rcre_rng_pcg_init(&rng, 42ULL);

    fprintf(f, "x,y,z\n");
    for (size_t i = 0; i < n; i++) {
        double base = 2.0 * box_muller(&rng);
        double x = base + 0.8 * box_muller(&rng);
        double y = 0.7 * base + 1.0 * box_muller(&rng);
        double z = 0.4 * x + 0.6 * y + 0.5 * box_muller(&rng);
        fprintf(f, "%.6f,%.6f,%.6f\n", x, y, z);
    }
    fclose(f);
    return 0;
}

int main(void) {
    rcre_hal_init();

    RCRE_Arena* arena   = rcre_arena_create(16 * 1024 * 1024);
    RCRE_Arena* scratch = rcre_arena_create(4 * 1024 * 1024);
    if (!arena || !scratch) {
        fprintf(stderr, "Error: arena allocation failed\n");
        if (arena) rcre_arena_destroy(arena);
        if (scratch) rcre_arena_destroy(scratch);
        return EXIT_FAILURE;
    }

    printf("=== RCRE Zero-Dependency Data Science Pipeline [%s] ===\n\n",
           rcre_hal.backend_name ? rcre_hal.backend_name : "scalar");

    const char* csv_path = "data/dataset.csv";
    if (write_synthetic_csv(csv_path, NUM_SAMPLES) != 0) {
        fprintf(stderr, "Error: could not write %s\n", csv_path);
        rcre_arena_destroy(scratch);
        rcre_arena_destroy(arena);
        return EXIT_FAILURE;
    }
    printf("1. Generated %d correlated 3D samples -> %s\n", NUM_SAMPLES, csv_path);

    RCRE_DataFrame df = {0};
    if (rcre_df_from_csv(csv_path, true, ',', arena, &df) != RCRE_OK) {
        fprintf(stderr, "Error: failed to parse %s\n", csv_path);
        rcre_arena_destroy(scratch);
        rcre_arena_destroy(arena);
        return EXIT_FAILURE;
    }
    printf("2. Ingested CSV via RCRE DataFrame: %zu rows x %zu columns\n\n", df.num_rows, df.num_cols);
    rcre_df_print(&df, 5);

    const size_t col_ids[3] = {0, 1, 2};
    const char*  col_names[3] = {"x", "y", "z"};
    RCRE_Tensor X = {0};
    if (rcre_df_to_tensor(&df, col_ids, 3, RCRE_DTYPE_F32, arena, &X) != RCRE_OK) {
        fprintf(stderr, "Error: df_to_tensor failed\n");
        rcre_arena_destroy(scratch);
        rcre_arena_destroy(arena);
        return EXIT_FAILURE;
    }

    printf("\n3. Welford Descriptive Statistics:\n");
    for (size_t c = 0; c < 3 && c < df.num_cols; c++) {
        const float* col_ptr = (const float*)df.columns[c].data;
        RCRE_StatSummary st = rcre_stat_describe(col_ptr, df.num_rows, scratch);
        rcre_arena_reset(scratch);
        printf("   [%s] mean=%+.3f  sd=%.3f  median=%+.3f  IQR=%.3f  range=[%+.3f, %+.3f]\n",
               col_names[c], st.mean, st.stddev, st.median, st.iqr, st.min, st.max);
    }

    RCRE_Tensor corr = rcre_stat_corr_matrix(&X, arena);
    printf("\n4. Pearson Correlation Matrix:\n");
    rcre_vis_corr_heatmap(&corr, col_names);

    RCRE_PCA pca = rcre_pca_fit(&X, 2, arena);
    if (pca.explained_variance_ratio) {
        printf("\n5. PCA (2 components): explained variance ratios = [%.3f, %.3f]\n",
               pca.explained_variance_ratio[0], pca.explained_variance_ratio[1]);
    }

    printf("\n6. Distribution of Feature 'x':\n");
    rcre_vis_histogram((const float*)df.columns[0].data, df.num_rows, 10, "Feature X");
    rcre_vis_boxplot((const float*)df.columns[0].data, df.num_rows, "Feature X", scratch);

    rcre_arena_destroy(scratch);
    rcre_arena_destroy(arena);
    return EXIT_SUCCESS;
}
