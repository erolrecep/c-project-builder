/**
 * @file main.c
 * @brief RCRE Zero-Dependency Image Processing Starter (ISO C23)
 *
 * Pure C23 pipeline with built-in PNG/BMP/PPM codecs and SIMD kernels:
 *  1. Synthesize a 256x256x3 RGB image tensor in RCRE_Arena
 *  2. Save PNG directly via rcre_codec_save_png() (zero stb_image!)
 *  3. SIMD Rec.601 RGB -> Grayscale (OpenCV 0-LSB parity)
 *  4. F32 Bilinear resize (256x256 -> 128x128), Gaussian blur, and Sobel edges
 */

#define RCRE_BAN_UNSAFE_CSTR
#include "rcre.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static RCRE_Tensor wrap_gray_u8_3d(const RCRE_Tensor* gray_2d) {
    RCRE_Tensor view = *gray_2d;
    view.ndim = 3;
    view.shape[2] = 1;
    view.strides[2] = 1;
    return view;
}

int main(void) {
    rcre_hal_init();

    RCRE_Arena* arena = rcre_arena_create(16 * 1024 * 1024);
    if (!arena) {
        fprintf(stderr, "Error: arena allocation failed\n");
        return EXIT_FAILURE;
    }

    printf("=== RCRE Zero-Dependency Image Processing [%s] ===\n",
           rcre_hal.backend_name ? rcre_hal.backend_name : "scalar");

    const size_t H = 256, W = 256;
    size_t rgb_shape[3] = {H, W, 3};
    RCRE_Tensor rgb = rcre_tensor_create(rgb_shape, 3, RCRE_DTYPE_U8, RCRE_LAYOUT_HWC, arena);
    uint8_t* p = (uint8_t*)rgb.data;

    for (size_t y = 0; y < H; y++) {
        for (size_t x = 0; x < W; x++) {
            size_t idx = (y * W + x) * 3;
            p[idx + 0] = (uint8_t)((x * 255) / W);
            p[idx + 1] = (uint8_t)((y * 255) / H);
            p[idx + 2] = (uint8_t)(((x ^ y) & 0xFF));
        }
    }

    if (rcre_codec_save_png(&rgb, "output_gradient.png") != RCRE_OK) {
        fprintf(stderr, "Error: failed to save output_gradient.png\n");
        rcre_arena_destroy(arena);
        return EXIT_FAILURE;
    }
    printf("✓ Saved output_gradient.png (%zux%zu RGB)\n", W, H);

    /* SIMD Rec.601 RGB -> Grayscale */
    size_t gray_shape[2] = {H, W};
    RCRE_Tensor gray = rcre_tensor_create(gray_shape, 2, RCRE_DTYPE_U8, RCRE_LAYOUT_HWC, arena);
    if (rcre_cv_rgb_to_gray(&rgb, &gray) != RCRE_OK) {
        fprintf(stderr, "Error: rcre_cv_rgb_to_gray failed\n");
        rcre_arena_destroy(arena);
        return EXIT_FAILURE;
    }
    RCRE_Tensor gray_3d = wrap_gray_u8_3d(&gray);
    if (rcre_codec_save_png(&gray_3d, "output_gray.png") != RCRE_OK) {
        fprintf(stderr, "Error: failed to save output_gray.png\n");
        rcre_arena_destroy(arena);
        return EXIT_FAILURE;
    }
    printf("✓ Saved output_gray.png (Rec.601 grayscale)\n");

    /* Convert RGB to F32 [0..1] for continuous bilinear resize (256x256 -> 128x128) */
    RCRE_Tensor rgb_f32 = rcre_tensor_create(rgb_shape, 3, RCRE_DTYPE_F32, RCRE_LAYOUT_HWC, arena);
    size_t small_shape[3] = {128, 128, 3};
    RCRE_Tensor resized_f32 = rcre_tensor_create(small_shape, 3, RCRE_DTYPE_F32, RCRE_LAYOUT_HWC, arena);
    RCRE_Tensor resized_u8  = rcre_tensor_create(small_shape, 3, RCRE_DTYPE_U8, RCRE_LAYOUT_HWC, arena);

    float* pf_rgb = (float*)rgb_f32.data;
    for (size_t i = 0; i < rgb.numel; i++) {
        pf_rgb[i] = (float)p[i] / 255.0f;
    }
    if (rcre_cv_resize_bilinear(&rgb_f32, &resized_f32) != RCRE_OK) {
        fprintf(stderr, "Error: rcre_cv_resize_bilinear failed\n");
        rcre_arena_destroy(arena);
        return EXIT_FAILURE;
    }
    const float* rf = (const float*)resized_f32.data;
    uint8_t* ru = (uint8_t*)resized_u8.data;
    for (size_t i = 0; i < resized_u8.numel; i++) {
        float v = rf[i] * 255.0f;
        ru[i] = (v <= 0.0f) ? 0u : ((v >= 255.0f) ? 255u : (uint8_t)v);
    }
    if (rcre_codec_save_png(&resized_u8, "output_resized.png") != RCRE_OK) {
        fprintf(stderr, "Error: failed to save output_resized.png\n");
        rcre_arena_destroy(arena);
        return EXIT_FAILURE;
    }
    printf("✓ Saved output_resized.png (128x128 bilinear)\n");

    /* Gaussian blur & Sobel edge magnitude on F32 grayscale */
    RCRE_Tensor gray_f32 = rcre_tensor_create(gray_shape, 2, RCRE_DTYPE_F32, RCRE_LAYOUT_HWC, arena);
    RCRE_Tensor blurred  = rcre_tensor_create(gray_shape, 2, RCRE_DTYPE_F32, RCRE_LAYOUT_HWC, arena);
    RCRE_Tensor dx       = rcre_tensor_create(gray_shape, 2, RCRE_DTYPE_F32, RCRE_LAYOUT_HWC, arena);
    RCRE_Tensor dy       = rcre_tensor_create(gray_shape, 2, RCRE_DTYPE_F32, RCRE_LAYOUT_HWC, arena);

    const uint8_t* g_u8 = (const uint8_t*)gray.data;
    float* g_f32 = (float*)gray_f32.data;
    for (size_t i = 0; i < H * W; i++) {
        g_f32[i] = (float)g_u8[i] / 255.0f;
    }

    if (rcre_cv_gaussian_blur(&gray_f32, &blurred, 1.2f, arena) != RCRE_OK ||
        rcre_cv_sobel(&blurred, &dx, &dy, arena) != RCRE_OK) {
        fprintf(stderr, "Error: Gaussian blur or Sobel failed\n");
        rcre_arena_destroy(arena);
        return EXIT_FAILURE;
    }

    size_t edge_shape[3] = {H, W, 1};
    RCRE_Tensor edges = rcre_tensor_create(edge_shape, 3, RCRE_DTYPE_U8, RCRE_LAYOUT_HWC, arena);
    uint8_t* ep = (uint8_t*)edges.data;
    const float* pdx = (const float*)dx.data;
    const float* pdy = (const float*)dy.data;
    for (size_t i = 0; i < H * W; i++) {
        float mag = sqrtf(pdx[i] * pdx[i] + pdy[i] * pdy[i]) * 255.0f;
        ep[i] = (mag > 255.0f) ? 255u : (uint8_t)mag;
    }
    if (rcre_codec_save_png(&edges, "output_sobel.png") != RCRE_OK) {
        fprintf(stderr, "Error: failed to save output_sobel.png\n");
        rcre_arena_destroy(arena);
        return EXIT_FAILURE;
    }
    printf("✓ Saved output_sobel.png (Gaussian + Sobel edge magnitude)\n");

    printf("Arena peak: %zu / %zu bytes (zero heap leaks)\n", arena->high_watermark, arena->capacity);
    rcre_arena_destroy(arena);
    return EXIT_SUCCESS;
}
