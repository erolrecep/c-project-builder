/**
 * @file main.c
 * @brief RCRE High Performance Computing Starter (ISO C23)
 *
 * Works out of the box with zero external dependencies using RCRE's
 * self-registering backends:
 *  - SIMD F64 HAL (NEON / AVX2 / AVX-512 / Scalar)
 *  - RCRE_ThreadPool work-stealing multi-threading
 *  - RCRE MPI shim (loopback oracle always available; real MPI opt-in)
 *  - RCRE GPU bridge (CPU oracle always available; CUDA/Metal opt-in)
 */

#define RCRE_BAN_UNSAFE_CSTR
#include "rcre.h"

#include <stdio.h>
#include <stdlib.h>

int main(void) {
    rcre_hal_init();

    RCRE_Arena* arena = rcre_arena_create(8 * 1024 * 1024);
    if (!arena) return EXIT_FAILURE;

    printf("=== RCRE HPC Runtime [%s] ===\n",
           rcre_hal.backend_name ? rcre_hal.backend_name : "scalar");

    /* 1. RCRE ThreadPool */
    RCRE_ThreadPool* pool = rcre_threadpool_create(0);
    printf("✓ ThreadPool initialized (%s)\n", pool ? "active" : "single-threaded fallback");

    /* 2. RCRE MPI shim (loopback oracle by default, real MPI when linked) */
    RCRE_MpiCtx* mpi = nullptr;
    if (rcre_mpi_open(nullptr, &mpi) == RCRE_OK && mpi) {
        int rank = rcre_mpi_rank(mpi);
        int size = rcre_mpi_size(mpi);
        double local_val = (double)(rank + 1) * 10.0;
        double global_sum = 0.0;
        rcre_mpi_allreduce_sum_f64(mpi, &local_val, &global_sum, 1);
        printf("✓ MPI shim active: rank %d/%d | allreduce sum = %.2f\n", rank, size, global_sum);
        rcre_mpi_close(mpi);
    }

    /* 3. RCRE GPU bridge (CPU conformance oracle always present) */
    RCRE_GpuCtx* gpu = rcre_gpu_open();
    if (gpu) {
        printf("✓ GPU bridge active: backend=%s\n", rcre_gpu_backend_name(gpu));
        rcre_gpu_close(gpu);
    }

    /* 4. F64 SIMD dot product */
    const size_t n = 4096;
    double* a = (double*)rcre_arena_alloc(arena, n * sizeof(double), 64);
    double* b = (double*)rcre_arena_alloc(arena, n * sizeof(double), 64);
    for (size_t i = 0; i < n; i++) {
        a[i] = 1.0;
        b[i] = (double)(i + 1);
    }
    double dot = rcre_hal.dot_f64(a, b, n);
    printf("✓ F64 SIMD dot product (%zu elems): %.1f (expected %.1f)\n",
           n, dot, (double)n * (double)(n + 1) / 2.0);

    if (pool) rcre_threadpool_destroy(pool);
    rcre_arena_destroy(arena);
    return EXIT_SUCCESS;
}
