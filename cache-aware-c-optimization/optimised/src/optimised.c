 /**
 * optimised.c
 *  */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Structure for arrays in optimised version
 *
 * Store the logical 3D array a[i][j][k] as a single contiguous block.
 */
struct ab {
    int *a;  /**< Pointer to contiguous storage for a[z * y * x] */
};

/**
 * Compute linear index for (i, j, k) with i varying fastest
 *
 * Logical dimensions: z (size of i), y (size of j), x (size of k).
 *
 * Memory layout: idx = i + z * j + z * y * k
 */
static inline long index_3d(int i, int j, int k, int z, int y) {
    return (long)i + (long)z * j + (long)z * y * k;
}

/**
 * Core computation function (optimised version)
 *
 * The loop structure and calls to rand() mirror the baseline implementation:
 * - Outer loop over h performs w time steps.
 * - For each h, first update a[i][j][k] with rand() % 3, then compute the values that would be stored in b[i][j][k] and accumulate them into t.
 *
 * Use contiguous storage and on-the-fly computation instead of int*** a/b.
 *
 * @param s Structure containing array 'a'
 * @param w Number of iterations (time steps)
 * @param x Size of k dimension
 * @param y Size of j dimension
 * @param z Size of i dimension
 * @return Sum t, identical to the baseline for the same seed
 */
long long int p(struct ab s, int w, int x, int y, int z) {
    long long int t = 0;

    for (int h = 0; h < w; h++) {
        /* Phase 1: update a with random increments (semantics unchanged) */
        for (int k = 0; k < x; k++) {
            long base_k = (long)z * y * k;  /* z * y * k */

            for (int j = 0; j < y; j++) {
                long base_kj = base_k + (long)z * j;  /* z * j + z * y * k */

                for (int i = 0; i < z; i++) {
                    long idx = base_kj + i;
                    s.a[idx] += rand() % 3;
                }
            }
        }

        /* Phase 2: compute sums that were stored in b and accumulate into t */
        for (int k = 0; k < x; k++) {
            long base_k = (long)z * y * k;

            for (int j = 1; j < y; j++) { /* start at 1, as in baseline */
                long base_kj   = base_k + (long)z * j;
                long base_kj_1 = base_k + (long)z * (j - 1);

                for (int i = 0; i < z; i++) {
                    long idx_curr = base_kj + i;
                    long idx_prev = base_kj_1 + i;

                    /* Value that would have been stored in b[i][j][k] */
                    int val = s.a[idx_curr] + s.a[idx_prev];
                    t += val;
                }
            }
        }
    }

    return t;
}

/* Main function with optimised memory allocation */
int main(void) {
    srand(1234);  /* Same seed as baseline */

    /* Problem dimensions (known at compile time) */
    const int w = 50;
    const int x = 100;
    const int y = 200;
    const int z = 300;

    struct ab s;

    long total_elements = (long)z * y * x; /* z * y * x elements */
    s.a = malloc(sizeof(int) * total_elements);
    if (!s.a) {
        fprintf(stderr, "Error: memory allocation failed\n");
        return 1;
    }

    /* Zero-initialise a: equivalent to baseline’s nested initialisation loops */
    memset(s.a, 0, sizeof(int) * total_elements);

    long long int t = p(s, w, x, y, z);
    printf("%lld\n", t);

    free(s.a);

    return 0;
}