#include <stdio.h>
#include <stdlib.h>

#define N 1000

void run_algorithm() {
    size_t size = N * N * sizeof(float);
    float *a = (float*)malloc(size);
    float *b = (float*)malloc(size);
    float *c = (float*)malloc(size);
    if (!a || !b || !c) return;

    for (int i = 0; i < N * N; i++) {
        a[i] = 1.0f;
        b[i] = 2.0f;
        c[i] = 0.0f;
    }

    for (int row = 0; row < N; row++) {
        for (int col = 0; col < N; col++) {
            float sum = 0;
            for (int k = 0; k < N; k++) {
                sum += a[row * N + k] * b[k * N + col];
            }
            c[row * N + col] = sum;
        }
    }

    free(a);
    free(b);
    free(c);
    return;
}
