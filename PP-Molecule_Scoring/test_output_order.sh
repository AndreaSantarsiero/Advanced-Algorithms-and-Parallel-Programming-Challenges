#!/bin/bash
# test_output_order.sh - Test that OUT lines are in exact same order

set -e

BUILD_DIR="build"
NUM_MOLECULES="${1:-1000}"
NUM_PROCS="${2:-4}"

echo "=== Building both executables ==="
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"
cmake ..
make -j$(nproc)
cd ..

echo ""
echo "=== Running main with $NUM_PROCS processes ($NUM_MOLECULES molecules) ==="
mpirun -np "$NUM_PROCS" "$BUILD_DIR"/main "$NUM_MOLECULES" > output_main.txt
echo "Output saved to output_main.txt"

echo ""
echo "=== Running main2 with $NUM_PROCS processes ($NUM_MOLECULES molecules) ==="
mpirun -np "$NUM_PROCS" "$BUILD_DIR"/main2 "$NUM_MOLECULES" > output_main2.txt
echo "Output saved to output_main2.txt"

echo ""
echo "=== Running sequential (1 process, $NUM_MOLECULES molecules) ==="
mpirun -np 1 "$BUILD_DIR"/main "$NUM_MOLECULES" > output_seq.txt
echo "Output saved to output_seq.txt"

echo ""
echo "=== Extracting OUT lines (preserving order) ==="
grep "^OUT " output_seq.txt > out_seq.txt
grep "^OUT " output_main.txt > out_main.txt
grep "^OUT " output_main2.txt > out_main2.txt

echo "=== Counting OUT lines ==="
SEQ_COUNT=$(wc -l < out_seq.txt)
MAIN_COUNT=$(wc -l < out_main.txt)
MAIN2_COUNT=$(wc -l < out_main2.txt)

echo "Sequential: $SEQ_COUNT lines"
echo "Main:       $MAIN_COUNT lines"
echo "Main2:      $MAIN2_COUNT lines"

echo ""
echo "=== Comparing exact order of OUT lines ==="

# Compare main vs sequential
if diff -q out_seq.txt out_main.txt > /dev/null 2>&1; then
    echo "✓ main has EXACT SAME order as sequential"
else
    echo "✗ main has DIFFERENT order than sequential"
    echo ""
    echo "First 10 differences:"
    diff out_seq.txt out_main.txt | head -20
fi

# Compare main2 vs sequential
if diff -q out_seq.txt out_main2.txt > /dev/null 2>&1; then
    echo "✓ main2 has EXACT SAME order as sequential"
else
    echo "✗ main2 has DIFFERENT order than sequential"
    echo ""
    echo "First 10 differences:"
    diff out_seq.txt out_main2.txt | head -20
fi

# Compare main vs main2
if diff -q out_main.txt out_main2.txt > /dev/null 2>&1; then
    echo "✓ main and main2 have EXACT SAME order"
else
    echo "✗ main and main2 have DIFFERENT order"
    echo ""
    echo "First 10 differences:"
    diff out_main.txt out_main2.txt | head -20
fi

# Cleanup intermediate files
rm out_seq.txt out_main.txt out_main2.txt

echo ""
echo "Done!"