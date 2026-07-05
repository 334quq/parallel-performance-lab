#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

#include "sandpile.h"
#include "arraymalloc.h"
#include "cart_init.h"
#include "types.h"
#include "halo.h"

int main(int argc, char *argv[])
{
    MPI_Comm comm_world = MPI_COMM_WORLD;
    int world_rank, world_size;

    CartInfo cart;
    int nx, ny;               /* local interior sizes */
    int **oldh, **newh;
    int **height, **tmpheight;

    int pileheight, offset;
    int step, maxstep, printfreq;
    int local_nchange, local_nactive;
    int global_nchange, global_nactive;
    int actual_steps;

    double t0, t1, elapsed, t_per_step;

    MPI_Datatype coltype;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(comm_world, &world_rank);
    MPI_Comm_size(comm_world, &world_size);

    /* Check command line */
    if (argc != 2) {
        if (world_rank == 0) {
            printf("Usage: sandpile <offset>\n");
        }
        MPI_Finalize();
        return 1;
    }

    /* Build 2D Cartesian topology: non-periodic in i, periodic in j */
    cart_init(comm_world, &cart);

    /* Global problem size must divide nicely over Px x Py */
    if (L % cart.dims[0] != 0 || L % cart.dims[1] != 0) {
        if (world_rank == 0) {
            printf("sandpile2d: ERROR, L=%d not divisible by dims=(%d,%d)\n",
                   L, cart.dims[0], cart.dims[1]);
        }
        MPI_Abort(comm_world, 1);
    }

    nx = L / cart.dims[0];   /* local size in i */
    ny = L / cart.dims[1];   /* local size in j */

    /* Set simulation parameters */
    pileheight = 2 * L * L;
    maxstep    = 5 * pileheight / 4;
    printfreq  = 5000;

    if (world_rank == 0) {
        offset = atoi(argv[1]);
        printf("sandpile2d: running on %d process(es)\n", world_size);
        printf("sandpile2d: L = %d, height = %d, offset = %d, maxstep = %d\n",
               L, pileheight, offset, maxstep);
    }

    /* Broadcast offset so every process knows where the initial pile is */
    MPI_Bcast(&offset, 1, MPI_INT, 0, comm_world);

    /* Allocate main arrays with halos: (nx+2) x (ny+2) */
    oldh = (int **) arraymalloc2d(nx + 2, ny + 2, sizeof(int));
    newh = (int **) arraymalloc2d(nx + 2, ny + 2, sizeof(int));

    /* Allocate full L x L arrays for IO */
    height    = (int **) arraymalloc2d(L, L, sizeof(int));
    tmpheight = (int **) arraymalloc2d(L, L, sizeof(int));

    /* Zero arrays including halos */
    for (int i = 0; i <= nx + 1; i++) {
        for (int j = 0; j <= ny + 1; j++) {
            oldh[i][j] = 0;
            newh[i][j] = 0;
        }
    }
    for (int i = 0; i < L; i++) {
        for (int j = 0; j < L; j++) {
            height[i][j]    = 0;
            tmpheight[i][j] = 0;
        }
    }

    /* Place initial pile at global (offset, offset) if it belongs to this rank */
    {
        int global_i = offset;
        int global_j = offset;

        int istart = cart.coords[0] * nx;
        int jstart = cart.coords[1] * ny;

        if (global_i >= istart && global_i < istart + nx &&
            global_j >= jstart && global_j < jstart + ny) {

            int local_i = global_i - istart;
            int local_j = global_j - jstart;

            /* remember halos: +1 on each index */
            oldh[local_i + 1][local_j + 1] = pileheight;
        }
    }

    /* Create column datatype for halo columns */
    create_column_type(nx, ny, &coltype);

    /* Time only the time-stepping loop: barrier to synchronise */
    MPI_Barrier(cart.comm_cart);
    t0 = MPI_Wtime();

    actual_steps = maxstep;

    for (step = 1; step <= maxstep; step++) {

        /* halo swap using non-blocking comms */
        halo_exchange(oldh, nx, ny, &cart, coltype);

        local_nchange = 0;
        local_nactive = 0;

        /* update interior points:
           - non-periodic in i (handled via MPI_PROC_NULL halos)
           - periodic in j via Cartesian topology (periods[1] = 1) */
        for (int i = 1; i <= nx; i++) {
            for (int j = 1; j <= ny; j++) {
                int h = oldh[i][j];

                /* cell tumbles if height > MAXH */
                if (h > MAXH) h = h - 4;

                /* gains sand if neighbours tumble */
                if (oldh[i-1][j] > MAXH) h = h + 1;
                if (oldh[i+1][j] > MAXH) h = h + 1;
                if (oldh[i][j-1] > MAXH) h = h + 1;
                if (oldh[i][j+1] > MAXH) h = h + 1;

                if (h != oldh[i][j]) local_nchange++;
                if (h > 0)          local_nactive++;

                newh[i][j] = h;
            }
        }

        /* copy back for next step (interior only) */
        for (int i = 1; i <= nx; i++) {
            for (int j = 1; j <= ny; j++) {
                oldh[i][j] = newh[i][j];
            }
        }

        /* global number of changes for termination */
        MPI_Allreduce(&local_nchange, &global_nchange, 1,
                      MPI_INT, MPI_SUM, cart.comm_cart);

        /* global number of active sites for monitoring */
        if (step % printfreq == 0 || global_nchange == 0) {
            MPI_Allreduce(&local_nactive, &global_nactive, 1,
                          MPI_INT, MPI_SUM, cart.comm_cart);

            if (cart.rank == 0) {
                printf("CHANGES step=%d global=%d active=%d\n",
                       step, global_nchange, global_nactive);
            }
        }

        if (global_nchange == 0) {
            actual_steps = step;
            break;
        }
    }

    MPI_Barrier(cart.comm_cart);
    t1 = MPI_Wtime();
    elapsed = t1 - t0;

    if (actual_steps <= 0) actual_steps = 1;
    t_per_step = elapsed / (double) actual_steps;

    if (cart.rank == 0) {
        printf("sandpile2d: steps=%d, time=%.6f s, time/step=%.6e s\n",
               actual_steps, elapsed, t_per_step);
    }

    /* Collect final configuration using copy + reduce.
       Each rank writes its local interior [1..nx][1..ny]
       into the correct global location of tmpheight. */

    /* 1. Pack the [1..nx][1..ny] of the current process into a one-dimensional buffer */
    int local_count = nx * ny;
    int *sendbuf = (int *) malloc(local_count * sizeof(int));
    if (!sendbuf) {
        fprintf(stderr, "rank %d: sendbuf malloc failed\n", cart.rank);
        MPI_Abort(cart.comm_cart, 1);
    }

    for (int i = 0; i < nx; i++) {
        for (int j = 0; j < ny; j++) {
            sendbuf[i * ny + j] = oldh[i+1][j+1];
        }
    }

    /* 2. Rank 0 allocates the receive buffer, and for other processes, recvbuf = NULL */
    int *recvbuf = NULL;
    if (cart.rank == 0) {
        recvbuf = (int *) malloc(local_count * cart.size * sizeof(int));
        if (!recvbuf) {
            fprintf(stderr, "rank 0: recvbuf malloc failed\n");
            MPI_Abort(cart.comm_cart, 1);
        }
    }

    /* 3. Gather the sendbuf of each process in rank order into recvbuf */
    MPI_Gather(sendbuf, local_count, MPI_INT,
               recvbuf, local_count, MPI_INT,
               0, cart.comm_cart);

    free(sendbuf);

    /* 4. rank 0: Reattach the blocks back to height[L][L] based on the coords of each rank. */
    if (cart.rank == 0) {
        /* Reset the "height" to zero */
        for (int i = 0; i < L; i++) {
            for (int j = 0; j < L; j++) {
                height[i][j] = 0;
            }
        }

        for (int r = 0; r < cart.size; r++) {
            int coords[2];
            MPI_Cart_coords(cart.comm_cart, r, 2, coords);

            int istart = coords[0] * nx;
            int jstart = coords[1] * ny;

            int *buf_r = recvbuf + r * local_count;

            for (int i = 0; i < nx; i++) {
                for (int j = 0; j < ny; j++) {
                    int ig = istart + i;
                    int jg = jstart + j;
                    height[ig][jg] = buf_r[i * ny + j];
                }
            }
        }

        free(recvbuf);

        /* Now, the "height" field contains the complete LxL height field. */
        sandwritedynamic("sand.ppm", height, L);
    }

    /* clean up */
    free(oldh);
    free(newh);
    free(height);
    free(tmpheight);

    free_column_type(&coltype);
    cart_free(&cart);

    MPI_Finalize();
    return 0;
}