/**
 * @file main.c
 * @brief OpenMP Parallel Computing Starter
 */

#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    const int n = 1000000;
    double sum = 0.0;

    printf("=== OpenMP Parallel Demo (max threads: %d) ===\n", omp_get_max_threads());

    double t0 = omp_get_wtime();
    #pragma omp parallel for reduction(+:sum)
    for (int i = 1; i <= n; i++) {
        sum += (double)i;
    }
    double t1 = omp_get_wtime();

    printf("Sum(1..%d) = %.0f (expected %.0f) in %.4f s\n",
           n, sum, (double)n * (double)(n + 1) / 2.0, t1 - t0);
    return EXIT_SUCCESS;
}
