# AAPP Primality Test (Monte Carlo)

This repository contains a Monte Carlo–style primality test implemented in C++,
following the course pseudocode (recursive modular exponentiation with an internal
check for nontrivial square roots of 1). It uses:
- Boost Multiprecision (512-bit / 1024-bit integers)
- Boost Random (random base and number generation)
- Google Benchmark (to measure performance and estimate time complexity)

The algorithm returns “probably prime” or “composite” for a given n. Even numbers are excluded early to avoid trivial cases.

--------------------------------------------------------------------------------
Requirements
--------------------------------------------------------------------------------
- g++ with C++11 support
- Boost (multiprecision, random)
- Google Benchmark (headers and shared library)

On Ubuntu/Debian:
  ```bash
  sudo apt-get update
  sudo apt-get install -y libboost-multiprecision-dev libboost-random-dev libboost-dev
  ```

--------------------------------------------------------------------------------
Benchmarks (Summary)
--------------------------------------------------------------------------------
Host summary from the run you provided:
- Date/time: 2025-10-16 23:01:35 +02:00
- CPU: 12 logical cores @ ~4.06 GHz
- Benchmark warned: CPU scaling enabled (real-time measurements may be noisy)

Two benchmark suites:

1) MC_PrimalityTest_Benchmark_1  (time vs bit-length)

   Observations:
   - Bit-length tested: 16 → 496 (step 16)
   - Mean time increases with bit-length; fitted growth ≈ 2.20·N^2 (Google Benchmark BigO estimate)
   - RMS of the fit: 21%
   - For large sizes (≈ 480–496 bits), per-call time is around 0.55 ms on this machine
   - Interpretation: while asymptotic expectations for big-integer modular exponentiation often
     suggest ~O(k^3) with schoolbook arithmetic (k = bit-length), in this practical range
     the fit trends closer to ~N^2. This can be due to constant factors, caches,
     recursion overheads, library backends, and the specific input distribution.

   Example entries:
   - 16 bits : ~3.0 μs
   - 128 bits: ~39 μs
   - 256 bits: ~117 μs
   - 384 bits: ~249 μs
   - 496 bits: ~566 μs

   Fit reported by Google Benchmark:
   - BigO: 2.20 N^2 (CPU: 2.21 N^2)
   - RMS : 21% (CPU: 21%)

2) MC_PrimalityTest_Benchmark_2  (time vs numeric value N, bit-length roughly stable)

   Observations:
   - Numeric range tested: from 5 up to about 4×10^9 (values taken in large steps)
   - Mean time per call remains nearly constant around ~5 μs despite the growth of N
   - Google Benchmark reports a logarithmic fit ≈ 161.55·log(N) with low RMS (4%),
     consistent with the idea that the dominant cost scales with bit-length rather than
     the absolute value of N (bit-length changes slowly with N, proportional to log2(N))

   Example entries:
   - 5                 : ~1.3 μs
   - 1.34×10^8         : ~4.6–4.7 μs
   - 1.07×10^9         : ~5.0 μs
   - 2.68×10^9         : ~5.1 μs
   - 4.03×10^9         : ~5.1 μs

   Fit reported by Google Benchmark:
   - BigO: 161.55 lgN (CPU: 162.76 lgN)
   - RMS : 4% (CPU: 4%)

--------------------------------------------------------------------------------
Interpretation & Notes
--------------------------------------------------------------------------------
- The benchmarks indicate runtime depends primarily on the bit-length (k) rather than the raw value of N.
- Suite 1 shows a practical growth closer to ~N^2 over the tested range; at larger bit-lengths or with different backends, the curve may trend steeper.
- Suite 2 remains almost flat with respect to N, aligning with the expectation that cost scales with log2(N).
- Even inputs are excluded early to avoid trivial early exits dominating averages and inflating variance.
- Real times can vary with CPU scaling, thermal throttling, and system load.

--------------------------------------------------------------------------------
How to Reproduce Clean Plots (Optional Tips)
--------------------------------------------------------------------------------
- Run with higher min time to reduce noise:
  ./primalityTest --benchmark_min_time=0.1
- Focus on higher bit-lengths (e.g., 128–512) to better expose asymptotic behavior.
- Keep input generation consistent (odd-only, fixed seed for reproducibility).
- Prefer CPU performance mode (disable aggressive scaling) if you want lower jitter.

--------------------------------------------------------------------------------
License and Credits
--------------------------------------------------------------------------------
- Boost: https://www.boost.org/
- Google Benchmark: https://github.com/google/benchmark

- This repository: academic use for Monte Carlo primality testing and performance measurement.
