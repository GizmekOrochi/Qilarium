/// @file Memory.hpp
/// @brief Independent controllers with a small bit-addressed space for each test.
#pragma once

#include <qilarium/assets/memory/MemoryController.hpp>

namespace memory_tests {

using namespace qilarium::assets::types;
using namespace qilarium::assets::memory;

struct Fixture {
    TypeController types{};
    LayoutController layouts{types};
    StorageController storage{types, layouts};
    MemoryController memory{types, layouts, storage};
    AddressSpaceId ram{memory.createAddressSpace("ram", 64, std::make_unique<BitStorageAccess>(64))};
};

} // namespace memory_tests
