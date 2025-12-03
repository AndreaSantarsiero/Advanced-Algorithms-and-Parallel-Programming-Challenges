#include <iostream>
#include <random>
#include <cmath>
#include <boost/multiprecision/cpp_int.hpp>
#include <boost/random.hpp>
#include <benchmark/benchmark.h>

using namespace boost::multiprecision;
using namespace boost::random;

// 2048-bit unsigned integer and 4096-bit intermediate for safe multiplication
using uint2048 = number<cpp_int_backend<0, 2048, signed_magnitude, checked, std::allocator<limb_type>>>;
using uint4096 = number<cpp_int_backend<0, 4096, signed_magnitude, checked, std::allocator<limb_type>>>;

// independent bits engine for 2048-bit values
typedef independent_bits_engine<mt19937, 2048, uint2048> random_2048_engine;

// single global engine + seeding helper
static random_2048_engine global_rng_2048;
static void ensure_global_rng_2048_seeded() {
  static bool seeded = false;
  if (!seeded) {
    global_rng_2048.seed(mt19937::result_type(std::random_device{}()));
    seeded = true;
  }
}

// generate a random uint2048 with up to `bits` bits; if require_exact_bits=true ensure MSB set
uint2048 random_2048_generator(int bits, bool require_exact_bits = false) {
  ensure_global_rng_2048_seeded();
  if (bits <= 0) return 0;
  uint2048 x = global_rng_2048();
  if (bits < 2048) {
    x &= ((uint2048(1) << bits) - 1); // mask to desired bit length
  }
  if (require_exact_bits && bits > 0) {
    x |= (uint2048(1) << (bits - 1)); // set top bit
  }
  return x;
}

// uniform inclusive draw in [lo, hi]
uint2048 uniform_inclusive_2048(uint2048 lo, uint2048 hi) {
  if (lo > hi) std::swap(lo, hi);
  ensure_global_rng_2048_seeded();
  boost::random::uniform_int_distribution<uint2048> dist(lo, hi);
  return dist(global_rng_2048);
}

// iterative modular exponentiation: computes a^e mod m using 4096-bit intermediate
uint2048 mod_pow(uint2048 a, uint2048 e, uint2048 m) {
  if (m == 1) return 0;
  uint2048 result = 1 % m;
  uint2048 base = a % m;
  // convert exponent to binary by repeatedly shifting
  while (e > 0) {
    if ((e & 1) != 0) {
      uint4096 tmp = uint4096(result) * uint4096(base);
      result = uint2048(tmp % uint4096(m));
    }
    uint4096 sq = uint4096(base) * uint4096(base);
    base = uint2048(sq % uint4096(m));
    e >>= 1;
  }
  return result;
}

// simple Fermat-style Monte Carlo primality test (single base)
// returns true if passes the Fermat check for one random base a in [2, n-1]
bool MC_PrimalityTest_2048(uint2048 n) {
  if (n < 2) return false;
  if (n < 4) return true;
  if ((n & 1) == 0) return false;

  uint2048 a = uniform_inclusive_2048(uint2048(2), n - uint2048(1));
  uint2048 r = mod_pow(a, n - uint2048(1), n);
  return (r == 1);
}

// Benchmark: complexity vs bit-length up to 2048
static void MC_PrimalityTest_2048_Benchmark_1(benchmark::State& state) {
  const int bits = static_cast<int>(state.range(0));
  for (auto _ : state) {
    state.PauseTiming();
    uint2048 n = random_2048_generator(bits, /*require_exact_bits=*/true);
    if ((n & 1) == 0) n += 1;
    state.ResumeTiming();

    benchmark::DoNotOptimize(MC_PrimalityTest_2048(n));
  }
  state.SetComplexityN(bits);
}

// Benchmark: complexity vs numeric range (keeps same shape as your original second benchmark)
static void MC_PrimalityTest_2048_Benchmark_2(benchmark::State& state) {
  uint32_t range = static_cast<int>(state.range(0));
  const int bits = std::max(1, int(std::log2(double(range))) + 1);
  for (auto _ : state) {
    state.PauseTiming();
    uint2048 n = random_2048_generator(bits);
    if ((n & 1) == 0) n += 1;
    state.ResumeTiming();

    benchmark::DoNotOptimize(MC_PrimalityTest_2048(n));
  }
  state.SetComplexityN(range);
}

// Register benchmarks: adjust ranges up to 2048 bits
BENCHMARK(MC_PrimalityTest_2048_Benchmark_1)
  ->DenseRange(64, 2048, 4)     // sample every 64 bits from 64..2048
  ->Complexity()
  ->MinTime(1.0)
  ->MeasureProcessCPUTime()
  ->DisplayAggregatesOnly(true)
  ->Repetitions(1);



BENCHMARK_MAIN();