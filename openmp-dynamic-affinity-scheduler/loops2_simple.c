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


/* Dynamic affinity scheduling state (simple version) */

#define MAX_THREADS 64

static int da_first[3]    = {1, 1, 1};
static int da_nthreads[3] = {0, 0, 0};

static int da_lo  [3][MAX_THREADS];
static int da_hi  [3][MAX_THREADS];
static int da_next[3][MAX_THREADS];
static int da_rem [3][MAX_THREADS];
static int da_exec[3][MAX_THREADS];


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


/* Simple dynamic affinity implementation (barrier + critical only) */

void runloop(int loopid)
{
#pragma omp parallel default(none) \
    shared(loopid, da_first, da_nthreads, \
           da_lo, da_hi, da_next, da_rem, da_exec, xx, yy, len, zz)
    {
        int tid    = omp_get_thread_num();
        int p      = omp_get_num_threads();
        int mywork = 0;

        /* Step 1: initialise / update local sets */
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

                /* Safety fallback: if sum(exec) < N, give tail to last thread */
                if (p_prev > 0 && base < N) {
                    da_hi[loopid][p_prev - 1] = N;
                }
            }

            for (int t = 0; t < da_nthreads[loopid]; t++) {
                da_next[loopid][t] = da_lo[loopid][t];
                da_rem [loopid][t] = da_hi[loopid][t] - da_lo[loopid][t];
                da_exec[loopid][t] = 0;
            }
        } /* end single */

#pragma omp barrier

        /* Step 2: dynamic affinity using a single critical region */
        while (1) {
            int start = 0;
            int count = 0;

#pragma omp critical(da_sched)
            {
                int owner  = -1;
                int p_here = da_nthreads[loopid];

                /* Prefer our own local set if it has work */
                if (da_rem[loopid][tid] > 0) {
                    owner = tid;
                } else {
                    /* Otherwise steal from the most loaded thread */
                    int max_rem = 0;
                    int max_t   = -1;
                    for (int t = 0; t < p_here; t++) {
                        if (da_rem[loopid][t] > max_rem) {
                            max_rem = da_rem[loopid][t];
                            max_t   = t;
                        }
                    }
                    if (max_t != -1 && max_rem > 0) {
                        owner = max_t;
                    }
                }

                if (owner != -1) {
                    int rem = da_rem[loopid][owner];
                    if (rem > 0) {
                        int chunk = rem / p;
                        if (chunk < 1)  chunk = 1;
                        if (chunk > rem) chunk = rem;

                        start = da_next[loopid][owner];
                        count = chunk;

                        da_next[loopid][owner] += count;
                        da_rem [loopid][owner] -= count;
                    }
                }
            } /* end critical */

            if (count <= 0) {
                break; /* no work left */
            }

            if (loopid == 1) {
                loop1chunk(start, start + count);
            } else {
                loop2chunk(start, start + count);
            }

            mywork += count;
        } /* while */

        /* Step 3: record work for the next repetition */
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
