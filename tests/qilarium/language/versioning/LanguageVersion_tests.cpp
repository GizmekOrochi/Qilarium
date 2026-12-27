/// @file LanguageVersion_tests.cpp
#include "support/Language.hpp"
using namespace language_tests;

TEST(LanguageHistory, TombstonesSurviveMerges) {
    VersionHistory h(LanguageBuilder().build());
    auto added = h.fork(0, {{"y", feature("y")}});
    auto removed = h.fork(added, {{"y", std::nullopt}});
    auto merged = h.merge(0, removed);
    auto again = h.merge(added, merged);
    CHECK(throws([&] { h.resolve(again, "y"); }));
    CHECK(h.resolve(added).features().contains("y"));
}
