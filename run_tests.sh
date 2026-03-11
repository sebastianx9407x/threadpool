#!/bin/bash
set -e

echo "Building..."
cd build && cmake .. && make
cd ..

echo ""
echo "Running Fibonacci tests..."
python3 tests/test_fibonacci.py

echo ""
echo "Running N-Queens tests..."
python3 tests/test_nqueens.py
