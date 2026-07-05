#!/usr/bin/env python3
from __future__ import annotations

import csv
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read_rows(path: Path) -> list[dict[str, str]]:
    with path.open(newline="") as f:
        return list(csv.DictReader(f))


def summarise_mpi() -> None:
    path = ROOT / "mpi-sandpile-scaling/results/strong_scaling.csv"
    rows = read_rows(path)
    first = rows[0]
    last = rows[-1]
    t1 = float(first["time_s"])
    tn = float(last["time_s"])
    speedup = t1 / tn
    print("MPI sandpile strong scaling")
    print(f"  {first['P']} rank:  {t1:.2f}s")
    print(f"  {last['P']} ranks: {tn:.2f}s")
    print(f"  Speedup:   {speedup:.2f}x")
    print()


def summarise_openmp() -> None:
    base = read_rows(ROOT / "openmp-dynamic-affinity-scheduler/results/static_times.csv")[-1]
    adv = read_rows(ROOT / "openmp-dynamic-affinity-scheduler/results/advanced_times.csv")[-1]
    loop2_base = float(base["loop2_time"])
    loop2_adv = float(adv["loop2_time"])
    print("OpenMP dynamic-affinity scheduler")
    print(f"  Threads: {adv['threads']}")
    print(f"  Static loop 2:   {loop2_base:.2f}s")
    print(f"  Advanced loop 2: {loop2_adv:.2f}s")
    print(f"  Improvement:     {loop2_base / loop2_adv:.2f}x")
    print()


if __name__ == "__main__":
    summarise_mpi()
    summarise_openmp()
