/// @file Type_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/assets/types/model/Type.hpp>
#include <unordered_set>

using namespace qilarium::assets::types;

TEST(TypeModel, EmptyIdentityIsInvalid) {
    CHECK(!TypeId{});
    CHECK(TypeId{"int"}.valid());
}

TEST(TypeModel, RevisionIsPartOfIdentity) {
    std::unordered_set<TypeId, TypeIdHash> ids{TypeId{"V0::int"}, TypeId{"V1::int"}, TypeId{"V0::int"}};
    CHECK_EQ(ids.size(), 2u);
    CHECK(!ids.contains(TypeId{"int"}));
}

TEST(TypeModel, ReplaceOnlyMatchingExtension) {
    ExtensionSet ext{};
    ext.set(4);
    ext.set(std::string("packed"));
    ext.set(5);
    CHECK_EQ(ext.size(), 2u);
    CHECK_EQ(*ext.get<int>(), 5);
    CHECK_EQ(*ext.get<std::string>(), "packed");
}

TEST(TypeModel, SnapshotRetainsOldValue) {
    ExtensionSet ext{};
    ext.set(4);
    auto snapshot{ext};
    ext.erase<int>();
    CHECK(ext.empty());
    CHECK_EQ(*snapshot.get<int>(), 4);
}

TEST(TypeModel, FrozenExtensionSetRejectsEveryMutation) {
    ExtensionSet ext{};
    ext.set(42);
    ext.freeze();
    CHECK(rejected([&] { ext.clear(); }, "immutable"));
    CHECK(rejected([&] { ext.erase<int>(); }, "immutable"));
    CHECK(rejected([&] { ext.set(7); }, "immutable"));
    CHECK_EQ(*ext.get<int>(), 42);
}

TEST(TypeModel, RegisterByInterface) {
    struct Base : TypeCapability {};

    struct Derived : Base {};

    TypeCapabilities caps{};
    auto &impl{caps.emplace<Base, Derived>()};
    CHECK(caps.get<Base>() == &impl);
    CHECK(!caps.has<Derived>());
    caps.freeze();
    CHECK(rejected([&] { caps.erase<Base>(); }));
    CHECK(caps.get<Base>() == &impl);
}
