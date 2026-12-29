/// @file InterpretationTree_tests.cpp
#include "support/Language.hpp"

using namespace language_tests;

namespace {

InterpretationUnit range(std::string text) {
    auto owner{std::make_shared<const source::Source>(sourceOf(std::move(text)))};
    return {owner, 0, owner->text.size()};
}

} // namespace

TEST(LanguageStructure, TreeValidatesAndRetainsSource) {
    InterpretationTree tree{};
    auto a{tree.enter({}, 0, range("x;"))};
    auto b{tree.enter(a, 0, range("y;"))};
    tree.leave(b, 3);
    tree.leave(a, 3);
    CHECK_EQ(tree.size(), 2u);
    CHECK(tree.get(b).parent == a);
    CHECK_EQ(tree.get(b).unit.source->text, "y;");
    CHECK_EQ(tree.get(a).exitVersion, 3u);
    CHECK(throws([&] { tree.enter(99, 2, range("z;")); }));
    CHECK(throws([&] { tree.leave(99, 2); }));
}
