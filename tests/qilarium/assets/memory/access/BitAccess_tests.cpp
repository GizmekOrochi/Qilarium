/// @file BitAccess_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/assets/memory/access/BitAccess.hpp>

#include "support/Memory.hpp"

using namespace memory_tests;

TEST(BitAccess, UnalignedBackendRoundTrip) {
    BitStorageAccess ram{17};
    BitAccess &bus{ram};
    bus.storeBits(5, BitValue::fromUnsigned(0xABC, 12));
    CHECK_EQ(bus.loadBits(5, 12).toUnsigned(), 0xABCu);
    CHECK_EQ(bus.loadBits(0, 5).toUnsigned(), 0u);
}

TEST(BitAccess, ConstViewSeesStorageChanges) {
    BitStorageAccess ram{32};
    auto &view{std::as_const(ram)};
    ram.storage().storeBits({8}, BitValue::fromUnsigned(17, 8));
    CHECK_EQ(view.loadBits(0, 16).toUnsigned(), 17u << 8);
    CHECK(&view.storage() == &ram.storage());
}

TEST(BitAccess, PartialOverwriteKeepsBothEnds) {
    BitStorageAccess ram{10};
    ram.storeBits(0, BitValue::fromUnsigned(1023, 10));
    ram.storeBits(1, BitValue(8));
    CHECK_EQ(ram.loadBits(0, 10).toUnsigned(), 513u);
}

TEST(BitAccess, RejectsOffEndEvenInLastByte) {
    BitStorageAccess ram{11};
    CHECK_EQ(ram.bitSize(), 11u);
    CHECK(rejected([&] { ram.storeBits(11, BitValue(1)); }));
    CHECK(rejected([&] { ram.loadBits(10, 2); }));
}
