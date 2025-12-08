# Advanced Algorithms and Parallel Programming Challenges

This repository contains two independent programming challenges developed for the **Advanced Algorithms** and **Parallel Programming** modules.  
Each challenge focuses on a different algorithmic or computational concept, combining theoretical ideas with practical C++ implementations.

---

## Challenge 1 — Monte Carlo Primality Test (Advanced Algorithms)

**Directory:** `AA-Primality_Test/`

This challenge implements a **probabilistic primality test** in C++, based on the Monte Carlo method taught in the course.

Key ideas involved:

- Recursive modular exponentiation.
- Detection of *nontrivial square roots of 1 mod n* (as in Miller-style tests).
- Use of random bases to reduce error probability.
- Use of Boost Multiprecision for large integers (512–1024 bits).
- Runtime measurement and complexity estimation using Google Benchmark.

The program outputs whether a given input number is **“probably prime”** or **“composite”**, following the Monte Carlo correctness guarantees.

The goal of the challenge is to understand:
- how probabilistic algorithms work,
- how complexity depends on bit-length,
- how to benchmark and interpret asymptotic behaviour in practice.

---

## Challenge 2 — Distributed Molecule Scoring with MPI (Parallel Programming)

**Directory:** `PP-Molecule_Scoring/`

This challenge extends a serial C++ program into a **parallel MPI application**.  
Given `N` molecules:

1. Rank 0 generates all molecules.
2. The dataset is evenly **scattered** across MPI processes.
3. Each process computes a score for its subset.
4. A **tree reduction** (using `MPI_Send`/`MPI_Recv`) merges local top-1% candidates.
5. Rank 0 obtains and prints the **global best 1%** of molecules.

The parallel implementation must produce exactly the same output as the serial reference program, while exploiting distributed memory in MPI.

The goal of the challenge is to learn:
- data distribution among processes,
- parallel computation in distributed memory,
- reduction patterns (tournament/tree reduction),
- how to maintain correctness while parallelizing a workflow.

---

## Purpose of This Repository

This repository serves as:
- a reference for the practical assignments of the course,
- a demonstration of algorithmic design across two domains:
  - **probabilistic algorithms** (Advanced Algorithms),
  - **distributed parallel programming** (MPI),
- a structured project with benchmarks, correctness constraints, and clean C++ implementations.

Each subproject includes its own detailed README with explanation, requirements, and usage instructions.
