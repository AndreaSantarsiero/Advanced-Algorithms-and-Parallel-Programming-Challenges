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
//function that recursively calculates (a^p) mod n
uint512  power(uint512 a, uint512 p, uint512 n, bool& isProbablyPrime) {
    if (p == 0){
        return uint512(1);
    }

    uint512 x = power(a, p/2, n, isProbablyPrime);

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

bool isProbablyPrime(uint512 n, int repetitions){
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
    bool isPrime = true;

    
    for (int i = 0; i < repetitions; ++i) {
        int bits = static_cast<int>(msb(n)) + 1;
        uint512 a;
        do {
            a = random_512_generator(bits);
        } while (a < 2 || a > n - 2);
        

        bool localPrime = true;
        uint512 result = power(a, n - 1, n, localPrime);
        if (result != 1 || !localPrime) {
            isPrime = false;
            break;
        }
    }
    return isPrime;
}


int main() {
    // test
    bool test = isProbablyPrime(uint512("13479973333575319897333507543509815336818572211270286240551805124797"), 5);
    std::cout << std::boolalpha << test << '\n';
    return 0;
}

    

