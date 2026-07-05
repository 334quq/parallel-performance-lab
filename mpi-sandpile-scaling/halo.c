#include "halo.h"

void halo_exchange(int **oldh, int nx, int ny,
                   const CartInfo *info, MPI_Datatype coltype)
{
    MPI_Request req[8];
    int nreq = 0;
    MPI_Comm comm = info->comm_cart;

    const int tag_ns = 1;
    const int tag_ew = 2;

    int i;

    /* 1. i Direction (N/S) halo: Always use MPI */

    // North halo row: receive into i = 0, j = 1..ny
    MPI_Irecv(&oldh[0][1], ny, MPI_INT,
              info->north, tag_ns, comm, &req[nreq++]);

    // South halo row: receive into i = nx+1, j = 1..ny
    MPI_Irecv(&oldh[nx+1][1], ny, MPI_INT,
              info->south, tag_ns, comm, &req[nreq++]);

    // Send first interior row i = 1 to north neighbour
    MPI_Isend(&oldh[1][1], ny, MPI_INT,
              info->north, tag_ns, comm, &req[nreq++]);

    // Send last interior row i = nx to south neighbour
    MPI_Isend(&oldh[nx][1], ny, MPI_INT,
              info->south, tag_ns, comm, &req[nreq++]);

    /* 2. j direction（W/E） halo：
          dims[1] > 1 -> use MPI
          dims[1] == 1 -> local wrap（serial-newbcs）*/

    if (info->dims[1] > 1)
    {
        // West halo column: receive into j = 0, i = 1..nx
        MPI_Irecv(&oldh[1][0], 1, coltype,
                  info->west, tag_ew, comm, &req[nreq++]);

        // East halo column: receive into j = ny+1, i = 1..nx=
        MPI_Irecv(&oldh[1][ny+1], 1, coltype,
                  info->east, tag_ew, comm, &req[nreq++]);

        // Send west interior column j = 1
        MPI_Isend(&oldh[1][1], 1, coltype,
                  info->west, tag_ew, comm, &req[nreq++]);

        // Send east interior column j = ny
        MPI_Isend(&oldh[1][ny], 1, coltype,
                  info->east, tag_ew, comm, &req[nreq++]);
    }
    else
    {
        /* only 1 column tile（P=1）：Implemented in the local array
           oldh[i][0]    = oldh[i][ny];
           oldh[i][ny+1] = oldh[i][1];
           with sandpile-newbcs.c completely same */
        for (i = 1; i <= nx; i++)
        {
            oldh[i][0]    = oldh[i][ny];
            oldh[i][ny+1] = oldh[i][1];
        }
    }

    // Complete all non-blocking communications
    if (nreq > 0)
    {
        MPI_Waitall(nreq, req, MPI_STATUSES_IGNORE);
    }
}