#include <stdio.h>
#include <stdlib.h>
#include <cuda_runtime.h>

#define N 50000000
#define THREADS_PER_BLOCK 256

__global__ void scalar_mult_kernel(float *a, float scalar, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) {
        a[i] = a[i] * scalar;
    }
}

int main() {
    size_t size = N * sizeof(float);
    float *h_a = (float*)malloc(size);
    for (int i = 0; i < N; i++) { h_a[i] = 1.0f; }
    
    float *d_a;
    cudaMalloc(&d_a, size);
    
    cudaMemcpy(d_a, h_a, size, cudaMemcpyHostToDevice);
    
    int blocks = (N + THREADS_PER_BLOCK - 1) / THREADS_PER_BLOCK;
    
    cudaEvent_t start, stop;
    cudaEventCreate(&start);
    cudaEventCreate(&stop);
    
    cudaEventRecord(start);
    scalar_mult_kernel<<<blocks, THREADS_PER_BLOCK>>>(d_a, 3.14f, N);
    cudaEventRecord(stop);
    
    cudaMemcpy(h_a, d_a, size, cudaMemcpyDeviceToHost);
    cudaEventSynchronize(stop);
    
    float milliseconds = 0;
    cudaEventElapsedTime(&milliseconds, start, stop);
    
    printf("[GPU Profiler] Kernel Time: %f ms\n", milliseconds);
    printf("[GPU Profiler] Memory footprint: %zu bytes allocated on device.\n", size);
    
    cudaFree(d_a);
    free(h_a);
    return 0;
}
