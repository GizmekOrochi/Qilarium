/// @file Storage_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/assets/types/model/Storage.hpp>
#include <unordered_set>

using namespace qilarium::assets::types;

TEST(BitStorageModel, EveryOffsetAndWidthPreservesNeighbors) {
    for (std::size_t offset{}; offset < 16; ++offset) {
        for (std::size_t width{1}; width <= 64; ++width) {
            BitStorage bits{80};
            bits.storeBits({}, BitValue::fromUnsigned(UINT64_MAX, 64));
            bits.storeBits({64}, BitValue::fromUnsigned(65535, 16));
            constexpr std::uint64_t pattern{0xA580C33C9001BD20ULL};
            bits.storeBits({offset}, BitValue::fromUnsigned(pattern, width));
            CHECK_EQ(bits.loadBits({offset}, width).toUnsigned(), pattern & (UINT64_MAX >> (64 - width)));
            for (std::size_t i{}; i < 80; ++i) {
                bool expected{i < offset || i >= offset + width || ((pattern >> (i - offset)) & 1)};
                CHECK_EQ(bits.bit(i), expected);
            }
        }
    }
}

TEST(BitStorageModel, WidthZeroAtEnd) {
    BitStorage bits{9};
    bits.storeBits({9}, BitValue{});
    CHECK(bits.loadBits({9}, 0).empty());
    CHECK_EQ(bits.byteSize(), 2u);
}

TEST(BitStorageModel, OverflowIsRejectedBeforeAllocation) {
    CHECK(rejected([] { BitStorage storage{SIZE_MAX}; }, "overflow"));
    CHECK(rejected([] { BitAddress{SIZE_MAX}.advanced(1); }, "overflow"));
}

TEST(BitStorageModel, FailedStorePreservesData) {
    BitStorage bits{8};
    bits.storeBits({}, BitValue::fromUnsigned(55, 8));
    CHECK(rejected([&] { bits.storeBits({6}, BitValue(3)); }, "bounds"));
    CHECK_EQ(bits.loadBits({}, 8).toUnsigned(), 55u);
    CHECK(rejected([&] { bits.loadBits({SIZE_MAX}, 1); }, "bounds"));
}

TEST(BitStorageModel, WideSliceCrossesWordBoundary) {
    BitValue v{129};
    v.insert(62, BitValue::fromUnsigned(0xFFFF, 16));
    CHECK_EQ(v.extract(61, 18).toUnsigned(), 0x1FFFEu);
    CHECK(rejected([&] { v.toUnsigned(); }, "64 bits"));
}

TEST(BitStorageModel, ShiftDoesNotLeakPaddingBits) {
    auto v{BitValue::fromUnsigned(31, 5)};
    CHECK_EQ(v.shiftedLeft(2).toUnsigned(), 28u);
    CHECK_EQ(v.shiftedRight(2).toUnsigned(), 7u);
    CHECK_EQ(v.shiftedRight(5).toUnsigned(), 0u);
    CHECK_EQ(v.shiftedLeft(SIZE_MAX).toUnsigned(), 0u);
    CHECK_EQ(v.toUnsigned(), 31u);
}

TEST(BitStorageModel, MaskRequiresMatchingWidths) {
    auto v{BitValue::fromUnsigned(0x35, 6)};
    CHECK_EQ(v.masked(BitValue::fromUnsigned(15, 6)).toUnsigned(), 5u);
    CHECK(rejected([&] { v.masked(BitValue(7)); }, "mask width"));
}

TEST(BitStorageModel, RangeChecksOnBothEnds) {
    BitValue v{7};
    CHECK(rejected([&] { v.bit(7); }));
    CHECK(rejected([&] { v.setBit(SIZE_MAX, true); }));
    CHECK(rejected([&] { v.extract(6, 2); }));
    CHECK(rejected([&] { v.insert(SIZE_MAX, BitValue(1)); }));
    CHECK(rejected([] { BitValue::fromUnsigned(0, 65); }));
}
