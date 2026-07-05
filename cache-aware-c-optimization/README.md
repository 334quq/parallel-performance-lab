# Cache-Aware C Optimisation

A small C performance study comparing a pointer-heavy 3D-array baseline with an optimised implementation that uses contiguous storage and computes temporary values on the fly.

The computation and random-number sequence are preserved so both versions produce the same final sum. The optimisation focuses on memory layout, allocation overhead, cache locality, and removing an unnecessary full-size temporary array.

## Build and run

Run the benchmark from this directory:

```bash
./benchmark.sh
```

The script builds and runs both versions multiple times, then prints average runtimes and speedup.

You can also build each version manually:

```bash
cd baseline && ./build.sh
cd ../optimised && ./build.sh
```

## Implementation notes

- `baseline/src/baseline.c` uses nested pointer allocation for 3D arrays and stores an intermediate array `b`.
- `optimised/src/optimised.c` stores the logical 3D array in one contiguous block.
- The optimised version computes the values that would have gone into `b` directly into the reduction sum.
- Both versions use the same seed and print the same final result.

## Files

```text
cache-aware-c-optimization/
├── baseline/
│   └── src/baseline.c
├── optimised/
│   └── src/optimised.c
└── benchmark.sh
```
