#include <stdio.h>
#include <stdlib.h>
#include <cuda_runtime.h>

#define N 2000
#define TILE_DIM 32

__global__ void matrix_transpose_kernel(float *d_in, float *d_out, int width, int height) {
    __shared__ float tile[TILE_DIM][TILE_DIM+1];
    
    int x = blockIdx.x * TILE_DIM + threadIdx.x;
    int y = blockIdx.y * TILE_DIM + threadIdx.y;
    
    if (x < width && y < height) {
        tile[threadIdx.y][threadIdx.x] = d_in[y * width + x];
    }
    
    __syncthreads();
    
    x = blockIdx.y * TILE_DIM + threadIdx.x; 
    y = blockIdx.x * TILE_DIM + threadIdx.y;
    
    if (x < height && y < width) {
        d_out[y * height + x] = tile[threadIdx.x][threadIdx.y];
    }
}

int main() {
    size_t size = N * N * sizeof(float);
    float *h_a = (float*)malloc(size);
    float *h_b = (float*)malloc(size);
    for (int i = 0; i < N * N; i++) { h_a[i] = (float)i; }
    
    float *d_a, *d_b;
    cudaMalloc(&d_a, size);
    cudaMalloc(&d_b, size);
    
    cudaMemcpy(d_a, h_a, size, cudaMemcpyHostToDevice);
    
    dim3 threads(TILE_DIM, TILE_DIM);
    dim3 blocks((N + TILE_DIM - 1) / TILE_DIM, (N + TILE_DIM - 1) / TILE_DIM);
    
    cudaEvent_t start, stop;
    cudaEventCreate(&start);
    cudaEventCreate(&stop);
    
    cudaEventRecord(start);
    matrix_transpose_kernel<<<blocks, threads>>>(d_a, d_b, N, N);
    cudaEventRecord(stop);
    
    cudaMemcpy(h_b, d_b, size, cudaMemcpyDeviceToHost);
    cudaEventSynchronize(stop);
    
    float milliseconds = 0;
    cudaEventElapsedTime(&milliseconds, start, stop);
    
    printf("[GPU Profiler] Kernel Time: %f ms\n", milliseconds);
    printf("[GPU Profiler] Memory footprint: %zu bytes allocated on device.\n", size * 2);
    
    cudaFree(d_a); cudaFree(d_b);
    free(h_a); free(h_b);
    return 0;
}
