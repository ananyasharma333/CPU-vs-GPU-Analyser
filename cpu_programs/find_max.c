#include <stdio.h>
#include <stdlib.h>

#define N 50000000

void run_algorithm() {
    float *a = (float*)malloc(N * sizeof(float));
    if (!a) return;

    for (int i = 0; i < N; i++) {
        a[i] = (float)(i % 1000);
    }
    a[N/2] = 5000.0f;

    float max_val = a[0];
    for (int i = 1; i < N; i++) {
        if (a[i] > max_val) {
            max_val = a[i];
        }
    }

    printf("Max computed: %f\n", max_val);
    free(a);
    return;
}
