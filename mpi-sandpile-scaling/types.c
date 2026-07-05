#include "types.h"

void create_column_type(int nx, int ny, MPI_Datatype *coltype)
{
    MPI_Datatype tmp;
    int stride = ny + 2;   /* full row length including halos */

    /* One element per row, nx rows, stride = ny+2 */
    MPI_Type_vector(nx, 1, stride, MPI_INT, &tmp);
    MPI_Type_commit(&tmp);

    *coltype = tmp;
}

void free_column_type(MPI_Datatype *coltype)
{
    if (*coltype != MPI_DATATYPE_NULL) {
        MPI_Type_free(coltype);
        *coltype = MPI_DATATYPE_NULL;
    }
}