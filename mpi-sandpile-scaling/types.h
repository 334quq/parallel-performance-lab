#ifndef TYPES_H
#define TYPES_H

#include <mpi.h>

/* Create / free column datatype for a (nx+2) x (ny+2) array
   allocated with arraymalloc2d. The datatype represents one
   vertical column of interior cells (nx elements, stride = ny+2). */

void create_column_type(int nx, int ny, MPI_Datatype *coltype);
void free_column_type(MPI_Datatype *coltype);

#endif /* TYPES_H */