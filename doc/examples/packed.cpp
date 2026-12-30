#include <Qilarium.hpp>
#include <iostream>
#include <memory>

int main() {
    namespace t = qilarium::assets::types;
    namespace m = qilarium::assets::memory;
    t::TypeController types{};
    types.definePrimitive("u2").bits(2).alignmentBits(1).commit();
    t::LayoutController layouts{types};
    t::StorageController storage{types, layouts};
    m::MemoryController memory{types, layouts, storage};
    auto ram = memory.createAddressSpace(
        "ram", 8, std::make_unique<m::BitStorageAccess>(8));
    auto region = memory.createRegion("all", {{ram, 0}, 8});
    for (unsigned i = 0; i < 4; ++i) {
        auto ref = memory.allocate(region, t::TypeId{"u2"});
        memory.store(ref, t::BitValue::fromUnsigned(i, 2));
        std::cout << ref.address.bitOffset << " -> "
                  << memory.load(ref).toUnsigned() << '\n';
    }
}
