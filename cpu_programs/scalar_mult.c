#include <stdio.h>
#include <stdlib.h>

#define N 50000000

void run_algorithm() {
    float *a = (float*)malloc(N * sizeof(float));
    if (!a) return;

    for (int i = 0; i < N; i++) {
        a[i] = 1.0f;
    }

    float scalar = 3.14f;
    for (int i = 0; i < N; i++) {
        a[i] = a[i] * scalar;
    }

    free(a);
    return;
}
