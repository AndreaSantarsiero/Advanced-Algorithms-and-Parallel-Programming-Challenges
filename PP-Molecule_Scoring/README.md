# Parallel Programming Challenge – MPI Molecule Scoring

## Overview

The goal of this project is to turn a serial C++ program that scores a collection of molecules and selects the best 1% of them into a parallel MPI application that distributes the work across multiple processes.

You are given:

- A data generator that creates a collection of `chem::molecule` objects.
- A scoring routine `chem::score(molecule)` that assigns a score to each molecule.
- A printing function `print_data(data)` used by the validator.
- An MPI-based main program skeleton in which you must add:
  - data distribution across processes, and
  - a reduction step that finds the global top 1% of molecules.

The serial reference program:

1. Rank 0 generates `N` molecules.
2. Rank 0 computes a score for each molecule.
3. It computes `num_output = max(1, floor(0.01 * N))`.
4. It uses `std::partial_sort` to keep the best `num_output` molecules.
5. It prints them with `print_data(data)`.

The parallel solution must produce **exactly the same set of molecules, in the same order**, regardless of the number of MPI processes (as long as the input size is a multiple of the number of processes).

---

## How the Implemented Solution Works

This section describes the main steps of the parallel algorithm implemented in `main.cpp`.

1. Data generation (rank 0)

   - Rank 0:
     - parses `num_data` from the command line,
     - calls `chem::generate_data(num_data)`,
     - obtains a vector `data` with `N = num_data` molecules.
   - Other ranks start with an empty `data`.

2. Data distribution (scatter)

   - Rank 0 computes:
     - `global_count = data.size()` (which is `N`),
     - `local_count = global_count / world_size`.
   - It is assumed that `num_data` is a multiple of the number of processes (`world_size`), so `local_count` is an integer.
   - Each process allocates a local vector `local_data` of size `local_count`.
   - `MPI_Scatter` is used (with `MPI_BYTE`) to distribute the molecules:
     - rank 0 sends `local_count` molecules to each process,
     - each process receives a contiguous subarray of the original `data`.
   - The union of all `local_data` across processes is exactly the original `data`.

3. Local scoring

   - Each process scores its own local molecules.
   - After this, every molecule in the global dataset has been scored exactly once, just like in the serial version.

4. Global top-1% size

   - Rank 0 computes `num_output` value and broadcast it to all ranks with `MPI_Bcast`, so every process knows how many global candidates must be kept.

5. Local top-k selection

   - Each process keeps at most `num_output` local candidates.
   - This yields the best (according to `chem::molecule` ordering) `local_k` molecules on each rank.
   - This step does not lose any potential global top-1% candidate, because no process can contribute more than `num_output` molecules to the global top `num_output`.

6. Tree reduction (tournament on top-k)

   - The processes perform a tree-shaped reduction using `MPI_Send` and `MPI_Recv`:
     - step = 1: ranks 1 -> 0, 3 -> 2, 5 -> 4, ...
     - step = 2: 2 -> 0, 6 -> 4, ...
     - step = 4: 4 -> 0, ...
   - At each step:
     - “Sender” ranks send:
       - first the number of candidates they hold,
       - then the corresponding `chem::molecule` array.
     - “Receiver” ranks:
       - receive the vector from their partner,
       - merge it with their own `local_data`,
       - run `partial_sort` again to keep only the best `num_output` molecules.
   - Ranks that send at a given step exit the loop for subsequent steps.
   - Ranks that do not have a valid partner in a given step simply do nothing in that step.
   - This scheme works correctly even if the number of processes is not a power of 2.

   Effectively, this implements a global:
     top_k(all molecules)
   by repeatedly merging and re-selecting top-k sets. The final set of candidates on rank 0 is exactly the same as running a single `partial_sort` on the full dataset, as done in the serial reference code.

7. Final output

   - A barrier ensures all processes are synchronized before printing.
   - Only rank 0 prints the data.
   - At this point, `local_data` on rank 0 contains the global best 1% of molecules, in the same order as the serial reference implementation.

---

## Repository Layout

The repository is structured as follows:

- `CMakeLists.txt`  
  Top-level CMake configuration file used to configure and build the project.

- `src/`  
  Contains all the source files:
  - `main.cpp`  
    The MPI-based implementation:
      - Initializes and finalizes MPI.
      - Generates data on rank 0.
      - Distributes molecules among processes.
      - Computes scores locally.
      - Runs the tree reduction to compute the global top 1%.
      - Prints the final result on rank 0.
  - `data.hpp` / `data.cpp`  
    Definitions related to `chem::molecule`, data generation (`chem::generate_data`), and the output routine (`print_data`).
  - `process.hpp` / `process.cpp`  
    Utilities or abstractions used by the main program to work with processes and possibly debug or trace the computation.
  - `mpi_error_check.h` / `mpi_error_check.c`  
    Helper functions that wrap MPI calls, check their return codes, and abort cleanly in case of errors.

---

## Prerequisites

You need the following tools installed on your system (example: Ubuntu):

- A C++ compiler (e.g., `g++`).
- CMake.
- An MPI implementation (e.g., MPICH or Open MPI).

On Ubuntu you can install a typical setup with:
```bash
sudo apt update
sudo apt install g++ cmake mpich
```

(Alternatively, you can install Open MPI with packages such as `openmpi-bin` and `libopenmpi-dev`.)

---

## Building the Project with CMake

From the project root (where `CMakeLists.txt` is located):

1. Create and enter a build directory (out-of-source build):
   ```bash
   mkdir -p build
   cd build
   ```

2. Configure the project with CMake:
   ```bash
   cmake ..
   ```

3. Build the project:
   ```bash
   cmake --build .
   ```

If everything is successful, CMake will produce an executable (the exact name is defined in `CMakeLists.txt`, typically via an `add_executable` directive).  
You can inspect `CMakeLists.txt` or list the `build` directory to find the generated binary.  
In the following commands, we will assume that the executable is named `main`.

---

## Running the Program

### Command-line arguments

The program expects one mandatory argument:

- `num_data`: total number of molecules to generate and process.

Constraints:

- `num_data` must be a positive integer.
- For the parallel execution, `num_data` is assumed to be a multiple of the number of MPI processes.

### Serial-style execution (single process)

To run the reference behavior with a single MPI process:
```bash
mpirun -np 1 ./main num_data
```

This mimics the serial version and is useful to generate reference outputs for correctness checks.

### Parallel execution with MPI

To exploit parallelism, run the executable with `mpirun` (or `mpiexec`) and specify the number of processes `P`:
```bash
mpirun --use-hwthread-cpus -np P ./main num_data
```

Where:

- `P` is the total number of MPI processes (often chosen ≤ number of hardware threads).
- `num_data` is the total number of molecules to generate.

Example:
```bash
# Run with 4 MPI processes and 100000 molecules
mpirun --use-hwthread-cpus -np 4 ./main 100000
```

Behind the scenes:

- MPI starts `P` copies of your program.
- Each copy computes its rank via `MPI_Comm_rank(MPI_COMM_WORLD, &world_rank)`.
- Rank 0 generates and scatters the full dataset.
- All ranks score their subset of molecules.
- The tree reduction collects and merges local top candidates into a global top 1%.
- Rank 0 prints the final selection using `print_data`.

The output printed by rank 0 is used by the validator to check whether the parallel implementation is correct.

---

## Notes on Correctness and Validation

- Running the program with a single process (`-np 1`) reproduces the serial reference behavior.
- Running with multiple processes must give **exactly the same output** (same molecules, same order) for the same `num_data`, as long as `num_data` is a multiple of the number of processes.
- You can test correctness by:
  - running with `-np 1` and saving the output,
  - running with `-np P` (e.g., 2, 4, 8, …),
  - comparing the outputs; they should match.

---

## Key Takeaways

- MPI uses **multiple processes** with independent memory spaces; there is no implicit shared memory.
- You must use MPI calls explicitly to:
  - distribute data (e.g., `MPI_Scatter`),
  - communicate and merge partial results (e.g., `MPI_Send`, `MPI_Recv`, `MPI_Bcast`).
- The number of “processors” in MPI typically means the number of MPI processes (`-np`), not necessarily the physical cores.
- The “1%” in this challenge is a **global** notion: you select the best 1% over all molecules, not 1% per process.
- The parallel solution is designed so that its final result is identical to the serial reference implementation, but computed in a distributed way.
