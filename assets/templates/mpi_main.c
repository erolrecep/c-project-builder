/**
 * @file main.c
 * @brief Classic MPI Distributed Computing Starter
 */

#include <math.h>
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);

    int rank = 0, size = 1;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    const long intervals = 1000000;
    const double width = 1.0 / (double)intervals;
    long start = (long)rank * (intervals / size);
    long end   = (rank == size - 1) ? intervals : (long)(rank + 1) * (intervals / size);

    double local_sum = 0.0;
    for (long i = start; i < end; i++) {
        double x = ((double)i + 0.5) * width;
        local_sum += 4.0 / (1.0 + x * x);
    }
    local_sum *= width;

    double pi_est = 0.0;
    MPI_Reduce(&local_sum, &pi_est, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        printf("=== MPI Pi Estimation (%d process(es)) ===\n", size);
        printf("Estimated Pi: %.10f\n", pi_est);
        printf("Tip: run 'make run-4' for 4 MPI processes.\n");
    }

    MPI_Finalize();
    return EXIT_SUCCESS;
}
