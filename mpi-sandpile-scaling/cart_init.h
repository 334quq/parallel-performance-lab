#ifndef CART_INIT_H
#define CART_INIT_H

#include <mpi.h>

// Information about the 2D Cartesian topology

typedef struct {
    MPI_Comm comm_cart;   // Cartesian communicator
    int size;             // number of processes
    int rank;             // rank in comm_cart
    int dims[2];          // Px, Py
    int coords[2];        // (cx, cy)
    int north, south;     // neighbours in i
    int west,  east;      // neighbours in j
} CartInfo;

void cart_init(MPI_Comm comm_world, CartInfo *info);
void cart_free(CartInfo *info);

#endif /* CART_INIT_H */