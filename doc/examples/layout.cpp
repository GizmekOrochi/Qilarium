#include <Qilarium.hpp>
#include <iostream>

int main() {
    namespace types = qilarium::assets::types;
    types::TypeController model{};
    model.definePrimitive("u5").bits(5).alignmentBits(1).commit();
    model.registerAlias("flags", types::TypeId{"u5"});
    types::LayoutController layouts{model};
    const auto layout = layouts.compute(types::TypeId{"flags"});
    std::cout << layout.bitSize << " bits, alignment "
              << layout.alignmentBits << '\n';
    std::cout << std::boolalpha << layout.byteAddressable() << '\n';
}
