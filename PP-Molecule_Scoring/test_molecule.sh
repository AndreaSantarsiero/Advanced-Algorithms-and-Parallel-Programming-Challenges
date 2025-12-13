#!/bin/bash
# run_comparison.sh - Run both main programs and sequential version, save outputs

set -e

BUILD_DIR="build"
NUM_MOLECULES="${1:-1000}"  # Default to 1000 if not specified
NUM_PROCS="${2:-4}"         # Default to 4 if not specified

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
echo "=== Summary ==="
echo "main (parallel):    $(grep -c "^OUT " output_main.txt) molecules"
echo "main2 (parallel):   $(grep -c "^OUT " output_main2.txt) molecules"
echo "sequential:         $(grep -c "^OUT " output_seq.txt) molecules"
echo ""
echo "Done! Check output_main.txt, output_main2.txt, and output_seq.txt"