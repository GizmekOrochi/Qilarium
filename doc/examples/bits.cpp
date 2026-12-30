#include <Qilarium.hpp>
#include <iostream>

int main() {
    auto bits = qilarium::assets::types::BitValue::fromUnsigned(5, 3);
    std::cout << bits.toUnsigned() << '\n';
    bits.setBit(1, true);
    std::cout << bits.toUnsigned() << '\n';
}
