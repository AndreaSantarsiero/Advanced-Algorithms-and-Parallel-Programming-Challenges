#include <iostream>
#include <random>
#include <cmath>
#include <boost/multiprecision/cpp_int.hpp>
#include <boost/random.hpp>



using namespace boost::multiprecision;
using namespace boost::multiprecision::literals;
using namespace boost::random;


//defining types
using uint512 = number<cpp_int_backend<512, 512, unsigned_magnitude, checked, void>>;
using uint1024 = number<cpp_int_backend<1024, 1024, unsigned_magnitude, checked, void>>;

//official random generation approach showed on boost documentation (https://www.boost.org/doc/libs/1_89_0/libs/multiprecision/doc/html/boost_multiprecision/tut/random.html)
//magari agiungiamo dei test dimostrando che i numeri generati hanno una distribuzione uniforme?
typedef independent_bits_engine<mt19937, 512, uint512> random_512_engine;

// new: single global engine and seeding helper so distributions can be used reliably
static random_512_engine global_rng;
static void ensure_global_rng_seeded() {
  static bool seeded = false;
  if (!seeded) {
    global_rng.seed(mt19937::result_type(std::random_device{}()));
    seeded = true;
  }
}

uint512 random_512_generator(int bits, bool require_exact_bits = false){
  ensure_global_rng_seeded();
  if (bits <= 0) return 0;

  uint512 x = global_rng();
  if (bits < 512) {
    x &= ((uint512(1) << bits) - 1);        // uniform in [0, 2^bits - 1]
  }
  if (require_exact_bits && bits > 0) {
    x |= (uint512(1) << (bits - 1));        // ensure exact bit-length
  }
  return x;
}

// new: draw uniformly from inclusive range [lo, hi] using Boost's uniform_int_distribution
uint512 uniform_inclusive(uint512 lo, uint512 hi) {
  if (lo > hi) std::swap(lo, hi);
  ensure_global_rng_seeded();
  boost::random::uniform_int_distribution<uint512> dist(lo, hi); // inclusive
  return dist(global_rng);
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

  // early exit with even numbers (common practice to avoid noise during primality test benchmarks)
  if ((n & 1) == 0) {
    return false;
  }

  isProbablyPrime = true;
  int bits = static_cast<int>(msb(n)) + 1;

  // sample a uniformly in the requested inclusive range [2, n-1]
  uint512 a = uniform_inclusive(uint512(2), n - uint512(1));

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

int main() {
    // test
    bool test = MC_PrimalityTest(uint512("13479973333575319897333507543509815336818572211270286240551805124790"));
    std::cout << std::boolalpha << test << '\n';
    return 0;
}

    

