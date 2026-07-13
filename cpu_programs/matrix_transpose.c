#include <stdio.h>
#include <stdlib.h>

#define N 2000

void run_algorithm() {
    size_t size = N * N * sizeof(float);
    float *a = (float*)malloc(size);
    float *b = (float*)malloc(size);
    if (!a || !b) return;

    for (int i = 0; i < N * N; i++) {
        a[i] = (float)i;
    }

    for (int row = 0; row < N; row++) {
        for (int col = 0; col < N; col++) {
            b[col * N + row] = a[row * N + col];
        }
    }

    free(a);
    free(b);
    return;
}
