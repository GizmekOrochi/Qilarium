/// @file AllocationStrategy_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/assets/memory/allocation/AllocationStrategy.hpp>

#include "support/Memory.hpp"

using namespace memory_tests;

namespace {

Allocation block(std::size_t offset, std::size_t size, std::size_t space = 1) {
    Allocation a{};
    a.range = {{{space}, offset}, size};
    return a;
}

const AddressRange pool{{{1}, 3}, 29};

} // namespace

TEST(AllocationStrategy, AlignmentAppliesToAbsoluteAddress) {
    LinearAllocationStrategy strategy{};
    for (std::size_t alignment{1}; alignment <= 16; ++alignment) {
        auto slot{strategy.place({pool, 5, alignment}, {})};
        CHECK(slot.has_value());
        CHECK_EQ((3 + slot->regionRelativeBitOffset) % alignment, 0u);
        CHECK(slot->regionRelativeBitOffset < alignment);
    }
}

TEST(AllocationStrategy, RejectsInvalidAndOversizedRequests) {
    LinearAllocationStrategy strategy{};
    CHECK(!strategy.place({pool, 0, 1}, {}));
    CHECK(!strategy.place({pool, 3, 0}, {}));
    CHECK(!strategy.place({pool, 30, 1}, {}));
    CHECK(!strategy.place({pool, SIZE_MAX, 8}, {}));
}

TEST(AllocationStrategy, ReleasedOrForeignBlocksDoNotOccupySpace) {
    LinearAllocationStrategy strategy{};
    Allocation used[]{block(3, 29), block(3, 29, 2)};
    used[0].state = AllocationState::Released;
    auto slot{strategy.place({pool, 29, 1}, used)};
    CHECK(slot.has_value());
    CHECK_EQ(slot->regionRelativeBitOffset, 0u);
}

TEST(AllocationStrategy, FirstHoleInUnsortedInput) {
    LinearAllocationStrategy strategy{};
    Allocation used[]{block(16, 8), block(3, 5)};
    auto slot{strategy.place({pool, 8, 8}, used)};
    CHECK(slot.has_value());
    CHECK_EQ(slot->regionRelativeBitOffset, 5u);
}

TEST(AllocationStrategy, OccupantCrossingLeftEdge) {
    LinearAllocationStrategy strategy{};
    Allocation used[]{block(0, 10)};
    auto slot{strategy.place({pool, 16, 8}, used)};
    CHECK(slot.has_value());
    CHECK_EQ(slot->regionRelativeBitOffset, 13u);
}

TEST(AllocationStrategy, CompareEveryEightBitOccupancyToFirstFit) {
    LinearAllocationStrategy strategy{};
    for (unsigned occupied{}; occupied <= 255; ++occupied) {
        std::vector<Allocation> blocks{};
        for (unsigned i{8}; i-- > 0;) {
            if (occupied & (1u << i)) {
                blocks.push_back(block(i, 1));
            }
        }
        for (unsigned width{1}; width <= 8; ++width) {
            for (unsigned align{1}; align <= 4; ++align) {
                unsigned start{};
                while (start + width <= 8 && (occupied & (((1u << width) - 1) << start))) {
                    start += align;
                }
                auto actual{strategy.place({{{{1}, 0}, 8}, width, align}, blocks)};
                CHECK_EQ(actual.has_value(), start + width <= 8);
                if (actual) {
                    CHECK_EQ(actual->regionRelativeBitOffset, start);
                }
            }
        }
    }
}
