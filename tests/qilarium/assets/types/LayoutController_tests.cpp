/// @file LayoutController_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/assets/types/LayoutController.hpp>
#include <qilarium/assets/types/TypeController.hpp>

using namespace qilarium::assets::types;

TEST(LayoutController, MissingTypeDoesNotPoisonSession) {
    TypeController types{};
    types.definePrimitive("octet").bits(8).alignmentBits(8).commit();
    LayoutController layouts{types};
    auto session{layouts.session()};
    CHECK(!layouts.hasLayout(TypeId{"missing"}));
    CHECK(rejected([&] { session.layoutOf(TypeId{"missing"}); }));
    CHECK(session.layoutOf(TypeId{"octet"}).byteAddressable());
}

TEST(LayoutController, AliasSharesSizeAndAlignment) {
    TypeController types{};
    types.definePrimitive("u5").bits(5).alignmentBits(1).commit();
    types.registerAlias("flags", TypeId{"u5"});
    LayoutController layouts{types};
    auto layout{layouts.compute(TypeId{"flags"})};
    CHECK_EQ(layout.bitSize, 5u);
    CHECK_EQ(layout.alignmentBits, 1u);
    CHECK(!layout.byteAddressable());
}

TEST(LayoutController, LayoutMetadataCannotBeChanged) {
    TypeController types{};
    types.definePrimitive("int").bits(32).commit();
    LayoutController layouts{types};
    auto layout{layouts.compute(TypeId{"int"})};
    CHECK(layout.extensions.frozen());
    CHECK(rejected([&] { layout.extensions.set(5); }));
}

TEST(LayoutController, MutatingResultDoesNotCorruptCache) {
    TypeController types{};
    types.definePrimitive("int").bits(32).commit();
    LayoutController layouts{types};
    auto session{layouts.session()};
    auto layout{session.layoutOf(TypeId{"int"})};
    layout.bitSize = 1;
    CHECK_EQ(session.layoutOf(TypeId{"int"}).bitSize, 32u);
}
