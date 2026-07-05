# Parallel Performance Lab

A compact portfolio repository for parallel and performance-oriented C/C++ work. It combines three related experiments into one coherent project: distributed-memory domain decomposition with MPI, shared-memory scheduling with OpenMP, and cache-aware memory-layout optimisation in C.

This is intentionally structured as a single repository rather than three small repositories. The combined layout gives reviewers one place to see the engineering theme, while each subproject remains independently buildable and easy to discuss in interviews.

## Projects

| Project | Focus | Main techniques | Example result |
|---|---|---|---|
| [`mpi-sandpile-scaling`](mpi-sandpile-scaling/) | 2D sandpile simulation | MPI Cartesian topology, non-blocking halo exchange, derived datatypes, strong/weak scaling | 512² case: 1 to 256 MPI ranks reduced runtime from 851.29s to 16.47s, about 51.7× speedup |
| [`openmp-dynamic-affinity-scheduler`](openmp-dynamic-affinity-scheduler/) | OpenMP loop scheduling | Static baseline, dynamic-affinity work stealing, per-thread locks, thread scaling | Loop 2 at 32 threads improved from 45.95s to 3.35s, about 13.7× faster than the static baseline |
| [`cache-aware-c-optimization`](cache-aware-c-optimization/) | Memory-layout optimisation | Pointer-heavy baseline vs contiguous storage, cache locality, allocation simplification | Local benchmark can be reproduced with `./benchmark.sh` |

## Repository layout

```text
parallel-performance-lab/
├── mpi-sandpile-scaling/
├── openmp-dynamic-affinity-scheduler/
├── cache-aware-c-optimization/
├── scripts/
│   └── summarise_results.py
├── GITHUB_UPLOAD_CHECKLIST.md
└── LICENSE-STATUS.md
```

## Quick start

Summarise the included benchmark CSV files:

```bash
python3 scripts/summarise_results.py
```

Build each project from its own directory:

```bash
cd mpi-sandpile-scaling && make
cd ../openmp-dynamic-affinity-scheduler && make
cd ../cache-aware-c-optimization && ./benchmark.sh
```

The MPI and OpenMP projects include optional Slurm scripts. They use placeholder account names and should be edited for your own cluster before submission.

## Why this should be one repository

The three pieces are small on their own, but together they tell a stronger story: measuring a baseline, changing one performance bottleneck at a time, validating correctness, and reporting speedups. For PhD applications and performance/HPC jobs, this combined form is more credible than three tiny repositories with repeated boilerplate.

If a subproject later grows into a larger tool, it can still be split into a standalone repository.
