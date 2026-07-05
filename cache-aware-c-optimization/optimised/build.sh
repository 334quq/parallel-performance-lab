#!/bin/bash
# Build script for optimised implementation

set -e

echo "Building optimised implementation..."
gcc -O3 -march=native -Wall -Wextra -pedantic src/optimised.c -o optimised

echo "Build successful!"
echo ""
echo "Running optimised version..."
echo "============================"
time ./optimised
echo "============================"
