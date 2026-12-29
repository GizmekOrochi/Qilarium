/// @file AssetTraits_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/assets/AssetTraits.hpp>
#include <qilarium/assets/atomic/AtomicIds.hpp>
#include <qilarium/assets/AssetTraits.hpp>
#include <set>

using namespace qilarium::assets;

TEST(AssetTraits, ExpressionMatchesParserDomain) {
    CHECK_EQ(atomic::domains::Expression.value, traits::Expression);
}

TEST(AssetTraits, LiteralsAreDistinctFromTheExpressionCategory) {
    CHECK_EQ(std::string(traits::Literal), "literal");
    CHECK(std::string_view(traits::Literal) != traits::Expression);
}
