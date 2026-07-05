#ifndef HALO_H
#define HALO_H

#include <mpi.h>
#include "cart_init.h"

/* Exchange four-way halos for oldh:
   oldh has dimensions (nx+2) x (ny+2) with halos.
   Interior indices: i = 1..nx, j = 1..ny.

   - vertical halos (rows) are communicated as contiguous buffers
   - horizontal halos (columns) use the column MPI datatype */

void halo_exchange(int **oldh, int nx, int ny,
                   const CartInfo *info, MPI_Datatype coltype);

#endif /* HALO_H */