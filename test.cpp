#include <boost/multiprecision/cpp_int.hpp>
#include <iostream>

int main() {
    using namespace boost::multiprecision;

    // Dynamically allocated up to 512 bits, signed
    using int_up_to_512 =
        number<cpp_int_backend<
            0,                     // MinBits: auto small buffer
            512,                   // MaxBits: maximum precision
            signed_magnitude,      // signed
            unchecked,             // unchecked overflow
            std::allocator<limb_type>>>; // dynamic allocator

    int_up_to_512 x = 42;

    std::cout << "Value: " << x << "\n";
    std::cout << "sizeof(int_up_to_512): " << sizeof(int_up_to_512) << " bytes\n";

    return 0;
}
