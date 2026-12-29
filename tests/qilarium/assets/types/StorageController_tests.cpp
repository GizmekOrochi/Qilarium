/// @file StorageController_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/assets/types/StorageController.hpp>
#include <qilarium/assets/types/TypeController.hpp>

using namespace qilarium::assets::types;

namespace {

struct Packed {
    TypeController types{};
    LayoutController layouts{types};
    StorageController storage{types, layouts};
    BitStorage data{13};
    TypeId type{"u5"};

    Packed() {
        types.definePrimitive("u5").bits(5).alignmentBits(1).commit();
        types.registerAlias("flags", type);
    }
};

} // namespace

TEST(StorageController, AliasAndOriginalReadSameBits) {
    Packed f{};
    f.storage.store(TypeId{"flags"}, f.data, {3}, BitValue::fromUnsigned(19, 5));
    CHECK_EQ(f.storage.load(f.type, f.data, {3}).toUnsigned(), 19u);
    CHECK_EQ(f.data.loadBits({}, 13).toUnsigned(), 19u << 3);
}

TEST(StorageController, WidthMismatchDoesNotWrite) {
    Packed f{};
    CHECK(rejected([&] { f.storage.store(f.type, f.data, {}, BitValue::fromUnsigned(11, 4)); }, "width"));
    CHECK_EQ(f.data.loadBits({}, 13).toUnsigned(), 0u);
}

TEST(StorageController, ExactTailFits) {
    Packed f{};
    f.storage.store(f.type, f.data, {8}, BitValue::fromUnsigned(31, 5));
    CHECK_EQ(f.storage.load(f.type, f.data, {8}).toUnsigned(), 31u);
    CHECK(rejected([&] { f.storage.load(f.type, f.data, {9}); }));
}

TEST(StorageController, MissingTypeCannotAccessRawBits) {
    Packed f{};
    CHECK(rejected([&] { f.storage.load(TypeId{"ghost"}, f.data, {}); }));
    CHECK(rejected([&] { f.storage.store(TypeId{"ghost"}, f.data, {}, BitValue(5)); }));
}
