#include <stdio.h>
#include <stdlib.h>

#define N 50000000

void run_algorithm() {
    float *a = (float*)malloc(N * sizeof(float));
    float *b = (float*)malloc(N * sizeof(float));
    float *c = (float*)malloc(N * sizeof(float));
    if (!a || !b || !c) return;

    for (int i = 0; i < N; i++) {
        a[i] = 1.0f;
        b[i] = 2.0f;
    }

    for (int i = 0; i < N; i++) {
        c[i] = a[i] + b[i];
    }

    free(a);
    free(b);
    free(c);
    return;
}
