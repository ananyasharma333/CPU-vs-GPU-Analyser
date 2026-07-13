#include <stdio.h>
#include <stdlib.h>

#define N 50000000

void run_algorithm() {
    float *a = (float*)malloc(N * sizeof(float));
    if (!a) return;

    for (int i = 0; i < N; i++) {
        a[i] = 1.0f;
    }

    float sum = 0.0f;
    for (int i = 0; i < N; i++) {
        sum += a[i];
    }

    printf("Sum computed: %f\n", sum);
    free(a);
    return;
}
