/**
 * @file main.cu
 * @brief NVIDIA CUDA Starter Kernel
 */

#include <cuda_runtime.h>
#include <stdio.h>
#include <stdlib.h>

__global__ void hello_cuda(void) {
    printf("Hello from CUDA GPU thread %d!\n", threadIdx.x);
}

int main(void) {
    printf("=== NVIDIA CUDA Demo ===\n");
    hello_cuda<<<1, 8>>>();
    cudaError_t err = cudaDeviceSynchronize();
    if (err != cudaSuccess) {
        fprintf(stderr, "CUDA error: %s\n", cudaGetErrorString(err));
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
