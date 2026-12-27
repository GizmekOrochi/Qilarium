/// @file AtomicIds_tests.cpp
#include "support/Assertions.hpp"
#include <novac/assets/atomic/AtomicIds.hpp>
#include <novac/assets/atomic/AtomicIds.hpp>
#include <novac/assets/AssetTraits.hpp>
#include <set>
using namespace novac::assets;
TEST(AtomicIds, BinaryFieldsMatchAstContract) {
    CHECK_EQ(atomic::fields::Left.value, "left");
    CHECK_EQ(atomic::fields::Right.value, "right");
    CHECK_EQ(atomic::fields::Operation.value, "op");
}
TEST(AtomicIds, GroupAndLiteralFields) {
    CHECK_EQ(atomic::fields::Expression.value, atomic::domains::Expression.value);
    CHECK_EQ(atomic::fields::Value.value, "value");
}
