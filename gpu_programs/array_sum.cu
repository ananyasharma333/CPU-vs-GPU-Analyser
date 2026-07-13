#include <stdio.h>
#include <stdlib.h>
#include <cuda_runtime.h>

#define N 50000000
#define THREADS_PER_BLOCK 256

__global__ void array_sum_kernel(float *d_in, float *d_out, int n) {
    __shared__ float sdata[THREADS_PER_BLOCK];
    
    int tid = threadIdx.x;
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    
    sdata[tid] = (i < n) ? d_in[i] : 0.0f;
    __syncthreads();
    
    for (int s = blockDim.x / 2; s > 0; s >>= 1) {
        if (tid < s) {
            sdata[tid] += sdata[tid + s];
        }
        __syncthreads();
    }
    
    if (tid == 0) {
        atomicAdd(d_out, sdata[0]);
    }
}

int main() {
    float *h_a = (float*)malloc(N * sizeof(float));
    float *h_out = (float*)malloc(sizeof(float));
    if (!h_a || !h_out) return 1;
    for (int i = 0; i < N; i++) h_a[i] = 1.0f;
    *h_out = 0.0f;
    
    float *d_a, *d_out;
    cudaMalloc(&d_a, N * sizeof(float));
    cudaMalloc(&d_out, sizeof(float));
    
    cudaMemcpy(d_a, h_a, N * sizeof(float), cudaMemcpyHostToDevice);
    cudaMemcpy(d_out, h_out, sizeof(float), cudaMemcpyHostToDevice);
    
    int blocks = (N + THREADS_PER_BLOCK - 1) / THREADS_PER_BLOCK;
    
    cudaEvent_t start, stop;
    cudaEventCreate(&start);
    cudaEventCreate(&stop);
    
    cudaEventRecord(start);
    array_sum_kernel<<<blocks, THREADS_PER_BLOCK>>>(d_a, d_out, N);
    cudaEventRecord(stop);
    
    cudaMemcpy(h_out, d_out, sizeof(float), cudaMemcpyDeviceToHost);
    cudaEventSynchronize(stop);
    
    float milliseconds = 0;
    cudaEventElapsedTime(&milliseconds, start, stop);
    
    size_t free_byte, total_byte;
    cudaMemGetInfo(&free_byte, &total_byte);
    
    printf("Sum computed: %f\n", *h_out);
    printf("[GPU Profiler] Kernel Time: %f ms\n", milliseconds);
    printf("[GPU Profiler] Memory footprint: %zu bytes allocated on device.\n", N * sizeof(float) + sizeof(float));
    
    cudaFree(d_a);
    cudaFree(d_out);
    free(h_a);
    free(h_out);
    return 0;
}
