# Parallel Programming Challenge – MPI Molecule Scoring

## Overview

The goal of this project is to take a serial C++ program that scores a collection of molecules and select the best 1% of them, and turn it into a parallel MPI application that distributes the work across multiple processes.

You are given:
- A data generator that creates a collection of `chem::molecule` objects.
- A scoring routine `chem::score(molecule)` that assigns a score to each molecule.
- A printing function `print_data(data)` used by the validator.
- An MPI-based main program skeleton that you must complete by adding the appropriate data distribution and reduction logic.

The challenge focuses on:
- Understanding the MPI execution model (multiple processes with separate memory spaces).
- Distributing data among processes.
- Performing a parallel computation.
- Collecting and reducing results to obtain the global top 1% of molecules.

---

## Problem Description (High-Level)

1. Rank 0 (the process with `world_rank == 0`) generates a dataset:
   - The total number of molecules `N` is read from the command line:
     - `argv[1]` is parsed as the number of molecules.
   - A call to `chem::generate_data(num_data)` creates a `std::vector<chem::molecule>`.

2. Only rank 0 initially has all the molecules. All other ranks start with an empty dataset.

3. Your task is to design and implement an MPI-based parallelization where:
   - The dataset is **distributed** among all processes.
   - Each process computes scores for **only its subset** of molecules using `chem::score`.
   - The results are then **combined** so that one process (typically rank 0) can determine the global **top 1%** of all molecules.

4. A key assumption (given by the challenge):
   - The total number of molecules `N` is a **multiple of the number of MPI processes**.
   - This simplifies the distribution: each process can handle exactly `N / P` molecules, where `P` is the total number of processes.

5. The final result:
   - One process (typically rank 0) must hold the globally best 1% of molecules.
   - This process calls `print_data(data)` to output the selected molecules.
   - The validator reads this output to verify correctness.

Important: the “1%” refers to **1% of the total number of molecules**, not 1% per process. Even though intermediate steps may use local top-1% selections to reduce communication, the final selection must reflect the global ranking across all molecules.

---

## Repository Layout

Typical structure of this challenge repository:

- `CMakeLists.txt`  
  Top-level CMake configuration file used to configure and build the project.

- `src/`  
  Contains all source files, including:
  - `main.cpp` – MPI skeleton with:
    - MPI initialization and finalization.
    - Data generation on rank 0.
    - Placeholders / comments indicating where to:
      - Distribute the data.
      - Perform local computation.
      - Collect and reduce results.
  - `data.hpp` / `data.cpp` – definitions and functions related to `chem::molecule`, data generation (`chem::generate_data`), and printing (`print_data`).
  - `process.hpp` / `process.cpp` – may contain utilities or abstractions related to the MPI processes and their work distribution.
  - `mpi_error_check.h` / `mpi_error_check.c` – helper functions to check MPI error codes and abort cleanly on failure.

- `README.md`  
  This file.

---

## Prerequisites

You need the following tools installed on your system (Ubuntu):

- A C++ compiler (e.g., `g++`).
- CMake.
- An MPI implementation (e.g., MPICH or Open MPI).

On Ubuntu you can install them with:

    sudo apt update
    sudo apt install g++ cmake mpich

(Alternatively, you can install Open MPI with suitable packages, e.g., openmpi-bin and libopenmpi-dev.)

---

## Building the Project with CMake

1. Clone or place the project in a directory of your choice, and move into the project root (where `CMakeLists.txt` is located).

   Example:

       cd /path/to/Advanced-Algorithms-and-Parallel-Programming-Challenges/PP-

2. Create a separate build directory (out-of-source build is recommended):

       mkdir -p build
       cd build

3. Configure the project with CMake:

   - Default build type:

         cmake ..

   - Or explicitly:

         cmake -DCMAKE_BUILD_TYPE=Release ..
         # or
         cmake -DCMAKE_BUILD_TYPE=Debug ..

4. Build the project:

       cmake --build .

   or equivalently:

       make -j$(nproc)

If everything is successful, this will produce an executable (the exact name is defined in `CMakeLists.txt`, typically via an `add_executable` line). You can inspect `CMakeLists.txt` or list the `build` directory to find the produced binary.

Example:

    ls

Look for the compiled executable (for example `pp_challenge`, `main`, or another project-specific name).

---

## Running the Program

### Command-line Arguments

The program expects one mandatory command-line argument:

- `num_data`: number of molecules to generate and process.

Usage pattern (serial idea):

    ./program_name num_data

Here, `num_data` must be a positive integer. The challenge also states that `num_data` is a multiple of the number of processes you will run with MPI.

### Running with MPI

To exploit parallelism, run the executable with `mpirun` (or `mpiexec`) and specify the number of processes `P`:

    mpirun -np P ./program_name num_data

Where:

- `P` is the total number of MPI processes (often chosen equal to the number of available cores).
- `num_data` is the total number of molecules to generate.

Example:

    # Run with 4 MPI processes and 100000 molecules
    mpirun -np 4 ./program_name 100000

Behind the scenes:

- MPI starts `P` copies of your program.
- Each copy obtains its rank via `MPI_Comm_rank(MPI_COMM_WORLD, &world_rank)`.
- Rank 0 generates the full dataset, distributes it to all ranks, and later collects results.
- All ranks compute scores for their subset of molecules.
- After a reduction phase, rank 0 selects the global top 1% and prints them.

The output printed by rank 0 is used by the validator to check whether your parallel implementation is correct.

---

## What You Are Expected to Implement

Within the provided MPI skeleton (mainly in `main.cpp` and possibly aided by helpers in `process.*`), you should:

1. **Data Distribution**
   - Starting from a `std::vector<chem::molecule>` that initially exists only on rank 0:
     - Divide the data into `P` equal chunks (because the total number of molecules is a multiple of `P`).
     - Send each chunk to its corresponding MPI process (including rank 0 itself).
   - This can be done using MPI collective operations (like `MPI_Scatter`/`MPI_Scatterv`) or point-to-point communications (`MPI_Send`/`MPI_Recv`).

2. **Parallel Scoring**
   - Each process runs `chem::score(molecule)` over only its local subset of molecules.
   - There is no shared memory: each process maintains its own vector with its assigned data.

3. **Global Reduction for Top 1%**
   - Each process computes a local selection of “best” molecules (e.g., local top candidates).
   - These candidates are sent to a designated process (typically rank 0).
   - Rank 0 combines all candidates and determines the global top 1%:
     - The number of molecules selected is 1% of the total `num_data` (not 1% per process).
     - A partial sort or another suitable selection algorithm is used to find the global best.

4. **Final Output**
   - The process holding the final global top 1% (typically rank 0) calls `print_data(data)` to print the results in the required format.
   - Other processes do not print any result data, to keep the output clean for automatic validation.

---

## Notes on Correctness and Validation

- The challenge is designed so that, if you run the program serially (only rank 0 processing all molecules), you obtain a reference output.
- When you parallelize the computation, you should still get exactly the same result for the same input `num_data`, regardless of the number of processes (as long as `num_data` is a multiple of the number of processes).
- You can test correctness by comparing outputs (e.g., for the same `num_data`, compare the output from a single-process run and a multi-process run).

---

## Key Takeaways

- MPI uses **multiple processes** with independent memory spaces to achieve parallelism.
- You must explicitly **communicate data** between processes using MPI calls.
- The “number of processors” in MPI context usually means the **number of MPI processes** you launch with `mpirun -np`, not directly the physical CPU cores.
- The “1%” in this challenge is a global concept: you want the best 1% of all molecules, not the best 1% per process.
