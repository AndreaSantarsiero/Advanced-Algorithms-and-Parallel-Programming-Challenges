#include <iostream>
#include <random>
#include <cmath>
#include <boost/multiprecision/cpp_int.hpp>
#include <boost/random.hpp>
#include <benchmark/benchmark.h>


using namespace boost::multiprecision;
using namespace boost::multiprecision::literals;
using namespace boost::random;


//defining types
using uint512 = number<cpp_int_backend<512, 512, unsigned_magnitude, checked, void>>;
using uint1024 = number<cpp_int_backend<1024, 1024, unsigned_magnitude, checked, void>>;

//official random generation approach showed on boost documentation (https://www.boost.org/doc/libs/1_89_0/libs/multiprecision/doc/html/boost_multiprecision/tut/random.html)
//magari agiungiamo dei test dimostrando che i numeri generati hanno una distribuzione uniforme?
typedef independent_bits_engine<mt19937, 512, uint512> random_512_engine;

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



bool isProbablyPrime;


//function that recursively calculates (a^p) mod n
uint512  power(uint512 a, uint512 p, uint512 n) {
  if (p == 0){
    return uint512(1);
  }

  uint512 x = power(a, p/2, n);

  uint1024 xx = uint1024(x) * uint1024(x);
  uint512 result = uint512(xx % uint1024(n));

  if (result == 1 && x != 1 && x != n - 1){
    isProbablyPrime = false;
  }

  if (p % 2 == 1){
    uint1024 prod = uint1024(result) * uint1024(a);
    result = uint512(prod % uint1024(n));
  }

  return result;
}


//main function that executes a Monte Carlo randomic approach of the primality test on a 512 bits number
bool MC_PrimalityTest(uint512 n) {
  //excluding edge cases to avoid computation problems
  if (n < 2) {
    return false;
  }
  else if (n < 4) {
    return true;
  }

  // early exit for even numbers to reduce noise in benchmarks
  if ((n & 1) == 0) {
    return false;
  }

  isProbablyPrime = true;
  int bits = static_cast<int>(msb(n)) + 1;

  uint512 a;
  do {
    a = random_512_generator(bits);
  } while (a < 2 || a > n - 2);

  uint512 result = power(a, n-1, n);

  if(result != 1 || !isProbablyPrime){
    //std::cout<<"The number "<<n<<" is composite."<<std::endl;
    return false;
  }
  else{
    //std::cout<<"The number "<<n<<" is prime."<<std::endl;
    return true;
  }
}


//creating fuctions that incapsulate MC_PrimalityTest to execute multiple benchmarks using Google Benchmark library
void MC_PrimalityTest_Benchmark_1(benchmark::State& state) {
  int bits = static_cast<int>(state.range(0));
  for (auto _ : state) {
    state.PauseTiming();
    uint512 n = random_512_generator(bits);
    // forza dispari per evitare casi banali troppo frequenti
    if ((n & 1) == 0) n += 1;
    state.ResumeTiming();
    benchmark::DoNotOptimize(MC_PrimalityTest(n));
  }
  // Usa la bit-length come N per un fit di complessità più sensato
  state.SetComplexityN(bits);
}

void MC_PrimalityTest_Benchmark_2(benchmark::State& state) {
  uint32_t range = static_cast<int>(state.range(0));
  for (auto _ : state) {
    state.PauseTiming();
    int bits = std::max(1, int(std::log2(double(range))) + 1);
    uint512 n = random_512_generator(bits);
    // forza dispari per coerenza con il test di primalità
    if ((n & 1) == 0) n += 1;
    state.ResumeTiming();
    benchmark::DoNotOptimize(MC_PrimalityTest(n));
  }
  // Qui la metrica N è il range "log-scalato"
  state.SetComplexityN(range);
}


//testing complexity related to the number of bits
BENCHMARK(MC_PrimalityTest_Benchmark_1)
  ->DenseRange(16, 512, 16)
  ->Complexity()
  ->DisplayAggregatesOnly(true);

//testing complexity related to the number itself
BENCHMARK(MC_PrimalityTest_Benchmark_2)
  ->DenseRange(5, 4294967295, 134217728)
  ->Complexity()
  ->DisplayAggregatesOnly(true);

BENCHMARK_MAIN();
