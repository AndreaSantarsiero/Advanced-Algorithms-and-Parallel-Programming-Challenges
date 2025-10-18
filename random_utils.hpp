#pragma once
#include <random>
#include <boost/multiprecision/cpp_int.hpp>
#include <boost/random.hpp>

using uint512 = boost::multiprecision::number<
  boost::multiprecision::cpp_int_backend<
    512, 512, boost::multiprecision::unsigned_magnitude,
    boost::multiprecision::checked, void>>;

using uint1024 = boost::multiprecision::number<
  boost::multiprecision::cpp_int_backend<
    1024, 1024, boost::multiprecision::unsigned_magnitude,
    boost::multiprecision::checked, void>>;

using random_512_engine = boost::random::independent_bits_engine<std::mt19937, 512, uint512>;

inline uint512 random_512_generator(int bits, bool require_exact_bits = false){
  static random_512_engine rng;
  static  bool seeded = false;
  if (!seeded) {
    rng.seed(std::mt19937::result_type(std::random_device{}()));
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