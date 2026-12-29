/// @file Capabilities_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/assets/types/model/Capabilities.hpp>
#include <unordered_set>

using namespace qilarium::assets::types;

TEST(TypeCapabilitiesModel, PartialByteComponent) {
    ComponentLayout c{0, 9, 15, 4};
    CHECK(!c.byteAligned());
    CHECK_EQ(c.byteOffset(), 1u);
    CHECK_EQ(c.sizeBytes(), 2u);
    CHECK_EQ(c.alignmentBytes(), 1u);
}

TEST(TypeCapabilitiesModel, AddressabilityRequiresBothSizeAndAlignment) {
    TypeLayout layout{};
    layout.bitSize = 16;
    CHECK(!layout.byteAddressable());
    layout.alignmentBits = 8;
    CHECK(layout.byteAddressable());
    layout.bitSize = 17;
    CHECK(!layout.byteAddressable());
    CHECK_EQ(layout.sizeBytes(), 3u);
}

TEST(TypeCapabilitiesModel, MissingComponentIsNotDereferenced) {
    TypeMember m{};
    CHECK(m.name().empty());
    CHECK(rejected([&] { m.type(); }, "no component"));
    CHECK(rejected([&] { m.extensions(); }, "no component"));
}

TEST(TypeCapabilitiesModel, MemberViewsItsComponent) {
    TypeComponent field{"color", TypeId{"rgb"}};
    field.extensions.set(15);
    TypeMember member{&field, 3};
    CHECK_EQ(member.name(), "color");
    CHECK(member.type() == field.type);
    CHECK_EQ(*member.extensions().get<int>(), 15);
}
