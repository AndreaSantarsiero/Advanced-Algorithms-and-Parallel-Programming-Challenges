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
  if (bits <= 0) return 0;

  // make the RNG thread-local and seed it once per thread to be safe
  thread_local random_512_engine rng;
  thread_local bool seeded = false;
  if (!seeded) {
    rng.seed(mt19937::result_type(std::random_device{}()));
    seeded = true;
  }

  uint512 x = rng();
  if (bits < 512) {
    x &= ((uint512(1) << bits) - 1);        // uniform in [0, 2^bits - 1]
  }
  if (require_exact_bits && bits > 0) {
    x |= (uint512(1) << (bits - 1));        // ensure exact bit-length
  }
  return x;
}



// benchmark (single sample per iteration; use Repetitions in BENCHMARK config)
static void BigIntMultiply_Benchmark(benchmark::State& state){
  const int bits = static_cast<int>(state.range(0));

  for (auto _ : state) {
    // prepare inputs outside timing
    state.PauseTiming();
    uint512 a = random_512_generator(bits, true);
    uint512 b = random_512_generator(bits, true);
    state.ResumeTiming();

    // do a single multiply inside timing
    uint1024 prod = uint1024(a) * uint1024(b);
    benchmark::DoNotOptimize(prod);
    benchmark::ClobberMemory();
  }

  // complexity measured against "bits"
  state.SetComplexityN(bits  );
}


BENCHMARK(BigIntMultiply_Benchmark)
  ->DenseRange(500, 512, 2)
  ->Complexity()
  // Run each case long enough to average out jitter (tweak as needed)
  ->MinTime(1.0)
  // Multiple repetitions give tighter confidence intervals and lower RMS
  ->Complexity(benchmark::BigO::oNSquared)
  ->ReportAggregatesOnly(true)
  // Process CPU time is less sensitive to scheduling pauses than wall time
  ->MeasureProcessCPUTime()
  // use benchmark repetitions instead of an internal batch size
  ->Repetitions(5);

BENCHMARK_MAIN();
