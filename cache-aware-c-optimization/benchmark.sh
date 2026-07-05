#!/bin/bash
# Cache-aware optimisation Benchmark Script
# Must be run from task_4/ directory

set -e

echo "======================================"
echo "  PERFORMANCE BENCHMARK COMPARISON"
echo "======================================"
echo ""

# Build both versions using their own build scripts
echo "[BUILD] Building baseline..."
(cd baseline && ./build.sh)

echo "[BUILD] Building optimised..."
(cd optimised && ./build.sh)

RUNS=10
baseline_times=()
optimised_times=()

echo "Running $RUNS iterations of each version..."
echo ""

# Run baseline
echo "Baseline:"
echo "---------"
for i in $(seq 1 $RUNS); do
    echo -n "Run $i: "
    result=$( { time -p ./baseline/baseline > /dev/null; } 2>&1 | awk '/real/ {print $2}' )
    echo "${result}s"
    baseline_times+=($result)
done

echo ""
echo "Optimised:"
echo "----------"
for i in $(seq 1 $RUNS); do
    echo -n "Run $i: "
    result=$( { time -p ./optimised/optimised > /dev/null; } 2>&1 | awk '/real/ {print $2}' )
    echo "${result}s"
    optimised_times+=($result)
done

# Compute stats (requires `bc`)
echo ""
echo "======================================"
echo "  RESULTS SUMMARY"
echo "======================================"

baseline_sum=0
for t in "${baseline_times[@]}"; do
    baseline_sum=$(echo "$baseline_sum + $t" | bc)
done
baseline_avg=$(echo "scale=3; $baseline_sum / $RUNS" | bc)

optimised_sum=0
for t in "${optimised_times[@]}"; do
    optimised_sum=$(echo "$optimised_sum + $t" | bc)
done
optimised_avg=$(echo "scale=3; $optimised_sum / $RUNS" | bc)

speedup=$(echo "scale=2; $baseline_avg / $optimised_avg" | bc)
improvement=$(echo "scale=1; ($baseline_avg - $optimised_avg) / $baseline_avg * 100" | bc)

echo "Baseline average:   ${baseline_avg}s"
echo "Optimised average:  ${optimised_avg}s"
echo "Speedup:            ${speedup}x"
echo "Improvement:        ${improvement}%"
echo "======================================"