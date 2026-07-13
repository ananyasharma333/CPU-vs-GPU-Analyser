#include <stdio.h>
#include <stdlib.h>
#include <cuda_runtime.h>
#include <float.h>

#define N 50000000
#define THREADS_PER_BLOCK 256

__device__ __forceinline__ float atomicMaxFloat (float * addr, float value) {
    float old;
    old = (value >= 0) ? __int_as_float(atomicMax((int *)addr, __float_as_int(value))) :
         __uint_as_float(atomicMin((unsigned int *)addr, __float_as_uint(value)));
    return old;
}

__global__ void find_max_kernel(float *d_in, float *d_out, int n) {
    __shared__ float sdata[THREADS_PER_BLOCK];
    
    int tid = threadIdx.x;
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    
    sdata[tid] = (i < n) ? d_in[i] : -FLT_MAX;
    __syncthreads();
    
    for (int s = blockDim.x / 2; s > 0; s >>= 1) {
        if (tid < s) {
            if (sdata[tid + s] > sdata[tid]) {
                sdata[tid] = sdata[tid + s];
            }
        }
        __syncthreads();
    }
    
    if (tid == 0) {
        atomicMaxFloat(d_out, sdata[0]);
    }
}

int main() {
    float *h_a = (float*)malloc(N * sizeof(float));
    float *h_out = (float*)malloc(sizeof(float));
    if (!h_a || !h_out) return 1;
    for (int i = 0; i < N; i++) h_a[i] = (float)(i % 1000);
    h_a[N/2] = 5000.0f;
    *h_out = -FLT_MAX;
    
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
    find_max_kernel<<<blocks, THREADS_PER_BLOCK>>>(d_a, d_out, N);
    cudaEventRecord(stop);
    
    cudaMemcpy(h_out, d_out, sizeof(float), cudaMemcpyDeviceToHost);
    cudaEventSynchronize(stop);
    
    float milliseconds = 0;
    cudaEventElapsedTime(&milliseconds, start, stop);
    
    size_t free_byte, total_byte;
    cudaMemGetInfo(&free_byte, &total_byte);
    
    printf("Max computed: %f\n", *h_out);
    printf("[GPU Profiler] Kernel Time: %f ms\n", milliseconds);
    printf("[GPU Profiler] Memory footprint: %zu bytes allocated on device.\n", N * sizeof(float) + sizeof(float));
    
    cudaFree(d_a); cudaFree(d_out);
    free(h_a); free(h_out);
    return 0;
}
