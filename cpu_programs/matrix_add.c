#include <stdio.h>
#include <stdlib.h>

#define N 2000

void run_algorithm() {
    size_t size = N * N * sizeof(float);
    float *a = (float*)malloc(size);
    float *b = (float*)malloc(size);
    float *c = (float*)malloc(size);
    if (!a || !b || !c) return;

    for (int i = 0; i < N * N; i++) {
        a[i] = 1.0f;
        b[i] = 2.0f;
    }

    for (int i = 0; i < N * N; i++) {
        c[i] = a[i] + b[i];
    }

    free(a);
    free(b);
    free(c);
    return;
}
