#include <iostream>
#include <random>
#include <boost/multiprecision/cpp_int.hpp>
#include <boost/random.hpp>
#include <benchmark/benchmark.h>

using namespace boost::multiprecision;
using namespace boost::random;

// types
using uint512  = number<cpp_int_backend<512,512,unsigned_magnitude,checked,void>>;
using uint1024 = number<cpp_int_backend<1024,1024,unsigned_magnitude,checked,void>>;

// random generator
typedef independent_bits_engine<mt19937,512,uint512> random_512_engine;

uint512 random_512_generator(int bits, bool require_exact_bits = false){
  static  random_512_engine rng;   
  static bool seeded = false;
  if (!seeded) {
    rng.seed(mt19937::result_type(std::random_device{}()));
    seeded = true;
  }
  if (bits <= 0) return 0;

  uint512 x = rng();
  if (bits < 512) {
    x &= ((uint512(1) << bits) - 1);        // uniform in [0, 2^bits - 1]
  }
  if (require_exact_bits && bits > 0) {
    x |= (uint512(1) << (bits - 1));        // ensure exact bit-length
  }
  return x;
}

// add a constant repeat factor (tune this for less noise)
constexpr int REPEATS = 6;

// benchmark
static void BigIntMultiply_Benchmark(benchmark::State& state){
  const int bits = static_cast<int>(state.range(0));
  const int repeats = REPEATS;
  std::vector<std::pair<uint512,uint512>> inputs;
  inputs.reserve(repeats);

  for (auto _ : state) {
    // prepare inputs outside timing
    state.PauseTiming();
    inputs.clear();
    for (int i = 0; i < repeats; ++i) {
      inputs.emplace_back(random_512_generator(bits, true),
                          random_512_generator(bits, true)); // True to have reliable bit length
    }
    state.ResumeTiming();

    // do many multiplies inside timing to reduce noise
    for (int i = 0; i < repeats; ++i) {
      uint1024 prod = uint1024(inputs[i].first) * uint1024(inputs[i].second);
      benchmark::DoNotOptimize(prod);
      benchmark::ClobberMemory();
    }
  }

  // complexity measured against "bits"
  state.SetComplexityN(bits);
}


BENCHMARK(BigIntMultiply_Benchmark)
  ->DenseRange(256, 512, 2)
  ->Complexity()
  // Run each case long enough to average out jitter (tweak as needed)
  ->MinTime(1.0)
  // Multiple repetitions give tighter confidence intervals and lower RMS
  ->Complexity(benchmark::BigO::oNSquared) 
  
  ->ReportAggregatesOnly(true)
  // Process CPU time is less sensitive to scheduling pauses than wall time
  ->MeasureProcessCPUTime();

BENCHMARK_MAIN();
