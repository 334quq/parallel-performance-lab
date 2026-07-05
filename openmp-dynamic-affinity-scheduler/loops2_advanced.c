#include <stdio.h>
#include <math.h>

#define N 2187
#define reps 1000

#include <omp.h>

double xx[N][N], yy[N][N], zz;
int len[N];

/* Prototypes */
void init1(void);
void init2(void);
void runloop(int loopid);
void loop1chunk(int lo, int hi);
void loop2chunk(int lo, int hi);
void valid1(void);
void valid2(void);


/* Dynamic affinity scheduling state (advanced version) */

#define MAX_THREADS 64

static int da_first[3]    = {1, 1, 1};
static int da_nthreads[3] = {0, 0, 0};

static int da_lo  [3][MAX_THREADS];
static int da_hi  [3][MAX_THREADS];
static int da_next[3][MAX_THREADS];
static int da_rem [3][MAX_THREADS];
static int da_exec[3][MAX_THREADS];

static omp_lock_t da_lock[3][MAX_THREADS];
static int        da_lock_init[3] = {0, 0, 0};


/* Initialisation and validation */

int main(int argc, char *argv[])
{
    double start1, start2, end1, end2;

    init1();

    start1 = omp_get_wtime();

    for (int r = 0; r < reps; r++) {
        runloop(1);
    }

    end1 = omp_get_wtime();

    valid1();

    printf("Total time for %d reps of loop 1 = %f\n",
           reps, (float)(end1 - start1));

    init2();

    start2 = omp_get_wtime();

    for (int r = 0; r < reps; r++) {
        runloop(2);
    }

    end2 = omp_get_wtime();

    valid2();

    printf("Total time for %d reps of loop 2 = %f\n",
           reps, (float)(end2 - start2));

    return 0;
}

void init1(void)
{
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            xx[i][j] = 0.0;
            yy[i][j] = 1.618 * (i + j);
        }
    }
}

void init2(void)
{
    int expr;

    for (int i = 0; i < N; i++) {
        expr = i % (4 * (i / 70) + 1);
        if (expr == 0) {
            len[i] = N / 3;
        } else {
            len[i] = 3;
        }
    }

    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            yy[i][j] = (double)(i * j + 1) / (double)(N * N);
        }
    }

    zz = 0.0;
}


/* Advanced dynamic affinity implementation (per-thread locks) */

void runloop(int loopid)
{
#pragma omp parallel default(none) \
    shared(loopid, da_first, da_nthreads, \
           da_lo, da_hi, da_next, da_rem, da_exec, \
           da_lock, da_lock_init, xx, yy, len, zz)
    {
        int tid    = omp_get_thread_num();
        int p      = omp_get_num_threads();
        int mywork = 0;

        /* Step 1: initialise / update local sets and locks */
#pragma omp single
        {
            int p_here = p;
            da_nthreads[loopid] = p_here;

            if (da_first[loopid]) {
                /* First repetition: static block distribution over i */
                int ipt = (N + p_here - 1) / p_here;
                for (int t = 0; t < p_here; t++) {
                    int lo = t * ipt;
                    int hi = (t + 1) * ipt;
                    if (hi > N) hi = N;
                    da_lo[loopid][t] = lo;
                    da_hi[loopid][t] = hi;
                }
                da_first[loopid] = 0;
            } else {
                /* Later reps: local set size = previous exec[t] */
                int base   = 0;
                int p_prev = da_nthreads[loopid];
                if (p_prev > p_here) p_prev = p_here;

                for (int t = 0; t < p_prev; t++) {
                    int sz = da_exec[loopid][t];
                    da_lo[loopid][t] = base;
                    da_hi[loopid][t] = base + sz;
                    base += sz;
                }

                if (p_prev > 0 && base < N) {
                    da_hi[loopid][p_prev - 1] = N;
                }
            }

            /* Initialise locks once per loopid */
            if (!da_lock_init[loopid]) {
                for (int t = 0; t < da_nthreads[loopid]; t++) {
                    omp_init_lock(&da_lock[loopid][t]);
                }
                da_lock_init[loopid] = 1;
            }

            for (int t = 0; t < da_nthreads[loopid]; t++) {
                da_next[loopid][t] = da_lo[loopid][t];
                da_rem [loopid][t] = da_hi[loopid][t] - da_lo[loopid][t];
                da_exec[loopid][t] = 0;
            }
        } /* end single */

#pragma omp barrier

        /* Step 2: dynamic affinity using per-thread locks */
        while (1) {
            int start = 0;
            int count = 0;

            /* First try to take work from our own local set */
            omp_set_lock(&da_lock[loopid][tid]);
            int rem_self = da_rem[loopid][tid];
            if (rem_self > 0) {
                int chunk = rem_self / p;
                if (chunk < 1)  chunk = 1;
                if (chunk > da_rem[loopid][tid]) {
                    chunk = da_rem[loopid][tid];
                }

                start = da_next[loopid][tid];
                count = chunk;

                da_next[loopid][tid] += count;
                da_rem [loopid][tid] -= count;
            }
            omp_unset_lock(&da_lock[loopid][tid]);

            if (count == 0) {
                /* Our local set is empty: steal from the most loaded thread */
                int best_owner = -1;
                int best_rem   = 0;

                /* Find thread with the largest rem[t] */
                for (int t = 0; t < da_nthreads[loopid]; t++) {
                    omp_set_lock(&da_lock[loopid][t]);
                    int rem_t = da_rem[loopid][t];
                    if (rem_t > best_rem) {
                        best_rem   = rem_t;
                        best_owner = t;
                    }
                    omp_unset_lock(&da_lock[loopid][t]);
                }

                if (best_owner == -1 || best_rem == 0) {
                    /* No work left globally */
                    break;
                }

                /* Take a chunk from best_owner's local set */
                omp_set_lock(&da_lock[loopid][best_owner]);
                int rem_b = da_rem[loopid][best_owner];
                if (rem_b > 0) {
                    int chunk = rem_b / p;
                    if (chunk < 1)  chunk = 1;
                    if (chunk > da_rem[loopid][best_owner]) {
                        chunk = da_rem[loopid][best_owner];
                    }

                    start = da_next[loopid][best_owner];
                    count = chunk;

                    da_next[loopid][best_owner] += count;
                    da_rem [loopid][best_owner] -= count;
                }
                omp_unset_lock(&da_lock[loopid][best_owner]);

                if (count == 0) {
                    /* Race: another thread stole the last chunk; retry */
                    continue;
                }
            }

            if (count <= 0) {
                break;
            }

            if (loopid == 1) {
                loop1chunk(start, start + count);
            } else {
                loop2chunk(start, start + count);
            }

            mywork += count;
        } /* while */

        da_exec[loopid][tid] = mywork;

#pragma omp barrier
    } /* end parallel */
}


/* Loop bodies and validation from reference implementation */

void loop1chunk(int lo, int hi) {
    int i,j;

    for (i = lo; i < hi; i++) {
        for (int j = 0; j < i; j++) {
            xx[i][j] += log(yy[i][j]) / (double) N;
        }
    }
}

void loop2chunk(int lo, int hi) {
    int i,j,k;

    double rNN    = 1.0 / (double)(N * N);
    double zztemp = 0.0;

    for (i = lo; i < hi; i++) {
        for (int j = 0; j < len[i]; j++) {
            for (int k = 0; k < j; k++) {
                zztemp += (k + 1) * yy[i][j] * yy[i][j] * rNN;
            }
        }
    }
#pragma omp atomic
    zz += zztemp;
}

void valid1(void) {

    double sumxx = 0.0;
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            sumxx += xx[i][j];
        }
    }
    printf("Loop 1 check: Sum of xx is %lf\n", sumxx);

}

void valid2(void) {

    printf("Loop 2 check: zz is %lf\n", zz);

}