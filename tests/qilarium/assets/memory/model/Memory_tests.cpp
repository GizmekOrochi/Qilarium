/// @file Memory_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/assets/memory/model/Memory.hpp>

#include "support/Memory.hpp"

using namespace memory_tests;

TEST(MemoryModel, UninitializedHandlesAreInvalid) {
    CHECK(!AddressSpaceId{});
    CHECK(!RegionId{});
    CHECK(!AllocationId{});
    CHECK(!LifetimeId{});
}

TEST(MemoryModel, HalfOpenInterval) {
    AddressRange region{{{1}, 5}, 3};
    CHECK(region.contains(region.begin));
    CHECK(region.contains(region.begin.advanced(2)));
    CHECK(!region.contains(region.begin.advanced(3)));
    CHECK(!region.contains(Address{{1}, 4}));
}

TEST(MemoryModel, EmptyRangesNeverOverlap) {
    AddressRange block{{{2}, 1}, 10};
    AddressRange point{{{2}, 3}, 0};
    CHECK(point.empty());
    CHECK(!block.overlaps(point));
    CHECK(!point.overlaps(block));
}

TEST(MemoryModel, AdjacentRangesAreDisjoint) {
    AddressRange a{{{1}, 5}, 3};
    AddressRange b{a.begin.advanced(3), 5};
    CHECK(!a.overlaps(b));
    CHECK(!b.overlaps(a));
}

TEST(MemoryModel, SeparateAddressSpaces) {
    AddressRange a{{{1}, 0}, 16};
    AddressRange b{{{2}, 0}, 16};
    CHECK(!a.contains(b));
    CHECK(!a.contains(b.begin));
    CHECK(!a.overlaps(b));
}

TEST(MemoryModel, OverflowIsCheckedForBothOperations) {
    AddressRange a{{{1}, SIZE_MAX - 1}, 2};
    CHECK(rejected<MemoryError>([&] { a.begin.advanced(2); }));
    CHECK(rejected<MemoryError>([&] { a.endBitOffset(); }));
}

TEST(MemoryModel, ExhaustiveSmallIntervals) {
    for (unsigned i{}; i < 8; ++i) {
        for (unsigned j{}; j < 8; ++j) {
            for (unsigned n{}; n <= 8; ++n) {
                for (unsigned m{}; m <= 8; ++m) {
                    AddressRange a{{{1}, i}, n}, b{{{1}, j}, m};
                    auto mask{[](unsigned start, unsigned length) { return ((1u << length) - 1) << start; }};
                    CHECK_EQ(a.overlaps(b), (mask(i, n) & mask(j, m)) != 0u);
                }
            }
        }
    }
}
