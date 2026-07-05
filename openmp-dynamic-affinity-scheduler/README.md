# OpenMP Dynamic-Affinity Scheduler

This project compares three versions of two computational loops:

1. a static block scheduler baseline,
2. a simple dynamic-affinity scheduler using a global critical section, and
3. an advanced dynamic-affinity scheduler using per-thread locks to reduce scheduling contention.

The goal is to preserve correctness while improving load balance across OpenMP threads.

## Build

```bash
make
```

This creates:

- `loops2` — static baseline
- `loops2_simple` — dynamic affinity with a critical section
- `loops2_advanced` — dynamic affinity with per-thread locks

## Run locally

```bash
export OMP_PROC_BIND=close
export OMP_PLACES=cores
export OMP_NUM_THREADS=8

./loops2
./loops2_simple
./loops2_advanced
```

Each executable prints validation values and total runtimes for 1000 repetitions of loop 1 and loop 2. The validation values should match across all versions.

## Cluster run

A Slurm runner is provided:

```bash
sbatch scripts/run_slurm.sh
```

Edit the placeholder account and module setup for your own cluster first.

## Results

Included CSV files in `results/` record thread counts and runtimes:

- `static_times.csv`
- `simple_times.csv`
- `advanced_times.csv`

At 32 threads, loop 2 improved from **45.95s** with static scheduling to **3.35s** with the advanced scheduler, about **13.7× faster** for that loop. The simple and advanced dynamic-affinity versions are close at this scale, while the lock-based version slightly reduces scheduling overhead.

## Files

```text
openmp-dynamic-affinity-scheduler/
├── loops2.c              # static baseline
├── loops2_simple.c       # dynamic affinity with critical section
├── loops2_advanced.c     # dynamic affinity with per-thread locks
├── scripts/run_slurm.sh  # benchmark runner with placeholder account
└── results/              # cleaned timing CSVs
```
