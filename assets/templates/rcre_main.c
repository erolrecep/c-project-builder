/**
 * @file main.c
 * @brief RCRE Core Starter Project (ISO C23, Zero External Dependencies)
 *
 * Demonstrates:
 *  - Dynamic SIMD HAL dispatch (rcre_hal_init)
 *  - 64-byte aligned linear memory arena (RCRE_Arena)
 *  - Safe zero-malloc strings (rcre_str.h + RCRE_BAN_UNSAFE_CSTR)
 *  - Contiguous tensor allocation & dot product
 */

#define RCRE_BAN_UNSAFE_CSTR
#include "rcre.h"

#include <stdio.h>
#include <stdlib.h>

int main(void) {
    rcre_hal_init();

    RCRE_Arena* arena = rcre_arena_create(4 * 1024 * 1024);
    if (!arena) {
        fprintf(stderr, "Error: failed to allocate RCRE arena\n");
        return EXIT_FAILURE;
    }

    RCRE_STRBUF_STACK(banner, 128);
    (void)rcre_strbuf_fmt(&banner, "RCRE Core Starter [HAL=%s]",
                          rcre_hal.backend_name ? rcre_hal.backend_name : "scalar");
    printf("=== %s ===\n", rcre_strbuf_cstr(&banner));

    size_t shape[2] = {4, 4};
    RCRE_Tensor a = rcre_tensor_create(shape, 2, RCRE_DTYPE_F32, RCRE_LAYOUT_HWC, arena);
    RCRE_Tensor b = rcre_tensor_create(shape, 2, RCRE_DTYPE_F32, RCRE_LAYOUT_HWC, arena);
    if (!a.data || !b.data) {
        rcre_arena_destroy(arena);
        return EXIT_FAILURE;
    }

    float* pa = (float*)a.data;
    float* pb = (float*)b.data;
    for (size_t i = 0; i < a.numel; i++) {
        pa[i] = (float)(i + 1);
        pb[i] = 2.0f;
    }

    float dot = rcre_hal.dot_f32(pa, pb, a.numel);
    printf("Tensor size: %zu elements | dot(a, b) = %.2f\n", a.numel, dot);
    printf("Arena used:  %zu / %zu bytes (O(1) teardown)\n", arena->offset, arena->capacity);

    rcre_arena_destroy(arena);
    return EXIT_SUCCESS;
}
