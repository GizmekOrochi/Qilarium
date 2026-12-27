/// @file EssentialTraits_tests.cpp
#include "support/Assertions.hpp"
#include <novac/assets/essentials/EssentialTraits.hpp>
#include <novac/assets/atomic/AtomicIds.hpp>
#include <novac/assets/AssetTraits.hpp>
#include <set>
using namespace novac::assets;
TEST(EssentialTraits, SharesAtomicExpressionDomain) {
    CHECK_EQ(std::string_view(essentials::traits::Expression), atomic::domains::Expression.value);
}
TEST(EssentialTraits, CategoriesCannotShadowOneAnother) {
    namespace e = essentials::traits;
    std::set<std::string_view> names{e::Expression, e::Statement, e::Declaration, e::Scope,
                                    e::Program, e::Callable, traits::Literal};
    CHECK_EQ(names.size(), 7u);
    CHECK(!names.contains(""));
}
