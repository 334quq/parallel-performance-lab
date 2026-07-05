#include <stdio.h>
#include "cart_init.h"

void cart_init(MPI_Comm comm_world, CartInfo *info)
{
    int periods[2] = {0, 1};  // non-periodic in i, periodic in j
    int reorder    = 1;       // allow rank reordering

    MPI_Comm_size(comm_world, &info->size);

    info->dims[0] = 0;
    info->dims[1] = 0;
    MPI_Dims_create(info->size, 2, info->dims);

    MPI_Cart_create(comm_world, 2, info->dims,
                    periods, reorder, &info->comm_cart);

    if (info->comm_cart == MPI_COMM_NULL) {
        // Should not happen for this simple case
        fprintf(stderr, "cart_init: ERROR, MPI_Cart_create returned MPI_COMM_NULL\n");
        MPI_Abort(comm_world, 1);
    }

    MPI_Comm_rank(info->comm_cart, &info->rank);
    MPI_Cart_coords(info->comm_cart, info->rank, 2, info->coords);

    // neighbours in dimension 0 (i): north (source), south (dest)
    MPI_Cart_shift(info->comm_cart, 0, 1, &info->north, &info->south);
    // neighbours in dimension 1 (j): west (source), east (dest)
    MPI_Cart_shift(info->comm_cart, 1, 1, &info->west,  &info->east);
}

void cart_free(CartInfo *info)
{
    if (info->comm_cart != MPI_COMM_NULL) {
        MPI_Comm_free(&info->comm_cart);
        info->comm_cart = MPI_COMM_NULL;
    }
}