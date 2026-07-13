#include <stdio.h>
#include <stdlib.h>

#define N 50000000

void run_algorithm() {
    float *a = (float*)malloc(N * sizeof(float));
    float *b = (float*)malloc(N * sizeof(float));
    if (!a || !b) return;

    for (int i = 0; i < N; i++) {
        a[i] = 1.0f;
        b[i] = 1.0f;
    }

    float dot = 0.0f;
    for (int i = 0; i < N; i++) {
        dot += a[i] * b[i];
    }

    printf("Dot Product computed: %f\n", dot);
    free(a);
    free(b);
    return;
}
