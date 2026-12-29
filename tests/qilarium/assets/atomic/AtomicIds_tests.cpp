/// @file AtomicIds_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/assets/atomic/AtomicIds.hpp>
#include <qilarium/assets/atomic/AtomicIds.hpp>
#include <qilarium/assets/AssetTraits.hpp>
#include <set>

using namespace qilarium::assets;

TEST(AtomicIds, BinaryFieldsMatchAstContract) {
    CHECK_EQ(atomic::fields::Left.value, "left");
    CHECK_EQ(atomic::fields::Right.value, "right");
    CHECK_EQ(atomic::fields::Operation.value, "op");
}

TEST(AtomicIds, GroupAndLiteralFields) {
    CHECK_EQ(atomic::fields::Expression.value, atomic::domains::Expression.value);
    CHECK_EQ(atomic::fields::Value.value, "value");
}
