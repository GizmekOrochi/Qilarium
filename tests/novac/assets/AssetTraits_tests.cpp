/// @file AssetTraits_tests.cpp
#include "support/Assertions.hpp"
#include <novac/assets/AssetTraits.hpp>
#include <novac/assets/atomic/AtomicIds.hpp>
#include <novac/assets/AssetTraits.hpp>
#include <set>
using namespace novac::assets;
TEST(AssetTraits, ExpressionMatchesParserDomain) {
    CHECK_EQ(atomic::domains::Expression.value, traits::Expression);
}
TEST(AssetTraits, LiteralsAreDistinctFromTheExpressionCategory) {
    CHECK_EQ(std::string(traits::Literal), "literal");
    CHECK(std::string_view(traits::Literal) != traits::Expression);
}
