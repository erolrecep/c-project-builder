/**
 * @file main.c
 * @brief RCRE Zero-Dependency Computer Vision Starter (ISO C23)
 *
 * Synthesizes a geometric checkerboard scene, runs Harris corner detection
 * with non-maximum suppression, and writes an annotated PNG.
 */

#define RCRE_BAN_UNSAFE_CSTR
#include "rcre.h"

#include <stdio.h>
#include <stdlib.h>

int main(void) {
    rcre_hal_init();

    RCRE_Arena* arena = rcre_arena_create(16 * 1024 * 1024);
    if (!arena) return EXIT_FAILURE;

    printf("=== RCRE Computer Vision Feature Detection [%s] ===\n",
           rcre_hal.backend_name ? rcre_hal.backend_name : "scalar");

    const size_t H = 256, W = 256;
    size_t gray_shape[2] = {H, W};
    size_t rgb_shape[3]  = {H, W, 3};

    RCRE_Tensor img_f32 = rcre_tensor_create(gray_shape, 2, RCRE_DTYPE_F32, RCRE_LAYOUT_HWC, arena);
    RCRE_Tensor vis_rgb = rcre_tensor_create(rgb_shape, 3, RCRE_DTYPE_U8, RCRE_LAYOUT_HWC, arena);
    float* pf = (float*)img_f32.data;
    uint8_t* pr = (uint8_t*)vis_rgb.data;

    /* Checkerboard pattern with crisp corners */
    for (size_t y = 0; y < H; y++) {
        for (size_t x = 0; x < W; x++) {
            bool white = (((x / 32) + (y / 32)) % 2) == 0;
            float v = white ? 1.0f : 0.1f;
            pf[y * W + x] = v;
            uint8_t u = (uint8_t)(v * 255.0f);
            size_t idx = (y * W + x) * 3;
            pr[idx + 0] = u;
            pr[idx + 1] = u;
            pr[idx + 2] = u;
        }
    }

    RCRE_CV_Descriptor* corners = nullptr;
    int corner_count = 0;
    if (rcre_cv_harris_detect(&img_f32, 1.5f, 0.01f, 5, &corners, &corner_count, arena) != RCRE_OK) {
        fprintf(stderr, "Error: Harris corner detection failed\n");
        rcre_arena_destroy(arena);
        return EXIT_FAILURE;
    }

    printf("✓ Detected %d Harris corner keypoints\n", corner_count);

    /* Mark detected corners in red */
    for (int i = 0; i < corner_count; i++) {
        int cx = (int)corners[i].pt.x;
        int cy = (int)corners[i].pt.y;
        for (int dy = -2; dy <= 2; dy++) {
            for (int dx = -2; dx <= 2; dx++) {
                int xx = cx + dx;
                int yy = cy + dy;
                if (xx >= 0 && xx < (int)W && yy >= 0 && yy < (int)H) {
                    size_t idx = ((size_t)yy * W + (size_t)xx) * 3;
                    pr[idx + 0] = 255;
                    pr[idx + 1] = 32;
                    pr[idx + 2] = 32;
                }
            }
        }
    }

    if (rcre_codec_save_png(&vis_rgb, "output_corners.png") == RCRE_OK) {
        printf("✓ Saved annotated keypoints -> output_corners.png\n");
    }

    rcre_arena_destroy(arena);
    return EXIT_SUCCESS;
}
