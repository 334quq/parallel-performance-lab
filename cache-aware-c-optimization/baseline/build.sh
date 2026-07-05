#!/bin/bash
# Build script for baseline implementation

set -e

echo "Building baseline implementation..."
gcc -O3 -march=native -Wall -Wextra -pedantic src/baseline.c -o baseline

echo "Build successful!"
echo ""
echo "Running baseline..."
echo "===================="
time ./baseline
echo "===================="
