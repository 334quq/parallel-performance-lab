# MPI Sandpile Scaling

A distributed-memory 2D sandpile simulation implemented with MPI. The project decomposes a global grid across a 2D Cartesian process topology, exchanges halo cells with non-blocking communication, and validates the parallel result against a serial reference implementation.

## Highlights

- 2D Cartesian communicator created with `MPI_Dims_create` and `MPI_Cart_create`.
- Four-way halo exchange using `MPI_Isend`/`MPI_Irecv`.
- Derived column datatype via `MPI_Type_vector` for east/west halos.
- Mixed boundaries: non-periodic in the first dimension and periodic in the second.
- Strong- and weak-scaling scripts plus cleaned CSV results.

## Build

On a system with an MPI compiler wrapper:

```bash
make
```

The default `Makefile` uses `cc` so it works on Cray-style environments. On a local machine you can override it:

```bash
make CC=mpicc
```

## Run

```bash
mpirun -np 16 ./sandpile 256
```

The argument is the initial offset. The default global grid size is defined in `sandpile.h`:

```c
#define L 512
```

The global size must be divisible by the process-grid dimensions selected by MPI.

## Validation

A serial reference implementation is kept in `serial-reference/`. The Slurm script below builds the serial and MPI versions, then compares the generated image hashes and `CHANGES` time series:

```bash
sbatch scripts/check_baseline.slurm
```

Edit the placeholder cluster account before submitting.

## Scaling results

Included cleaned CSV files:

- `results/strong_scaling.csv`
- `results/weak_scaling.csv`

Strong scaling for a 512² grid:

| MPI ranks | Process grid | Runtime (s) | Time/step (s) |
|---:|---:|---:|---:|
| 1 | 1×1 | 851.29 | 1.450e-03 |
| 16 | 4×4 | 88.91 | 1.515e-04 |
| 64 | 8×8 | 31.95 | 5.442e-05 |
| 256 | 16×16 | 16.47 | 2.805e-05 |

The 1-rank to 256-rank speedup is approximately **51.7×**. The sub-linear efficiency is expected because communication, synchronisation, and final gathering become more significant as the local tile size shrinks.

## Files

```text
mpi-sandpile-scaling/
├── sandpile2d.c          # MPI driver and time-stepping loop
├── cart_init.c/.h        # Cartesian process topology helper
├── halo.c/.h             # Non-blocking halo exchange
├── types.c/.h            # MPI derived datatype setup
├── serial-reference/     # Serial reference implementation
├── scripts/              # Slurm scripts with placeholder account names
└── results/              # Cleaned benchmark CSVs
```
