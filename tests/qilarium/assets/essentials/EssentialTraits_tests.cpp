/// @file EssentialTraits_tests.cpp
#include "support/Assertions.hpp"
#include <qilarium/assets/essentials/EssentialTraits.hpp>
#include <qilarium/assets/atomic/AtomicIds.hpp>
#include <qilarium/assets/AssetTraits.hpp>
#include <set>
using namespace qilarium::assets;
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
