/// @file VersionHistory_tests.cpp
#include "support/Language.hpp"
using namespace language_tests;

TEST(LanguageHistory, RejectInvalidChangesAndKeepHead) {
    Language lang(standardLanguage());
    auto& h = lang.history();
    LanguageReflection r(h);
    CHECK(throws([&] { r.set(0, "int", "size", -1); }));
    CHECK(throws([&] { r.set(0, "int", "bits", 0); }));
    CHECK(throws([&] { r.set(0, "int", "bits", std::string("oops")); }));
    CHECK(throws([&] { r.set(0, "int", "name", std::string("new")); }));
    CHECK(throws([&] { r.get(0, "int", "missing"); }));
    CHECK(throws([&] { h.fork(0, {{"int", std::nullopt}}); }));
    CHECK(throws([&] { h.fork(0, {{"x", feature("x")}, {"x", feature("x")}}); }));
    CHECK(throws([&] { lang.activate(1); }));
    CHECK_EQ(lang.head(), 0u);
    CHECK_EQ(h.fork(0, {}), 1u);
}

TEST(LanguageHistory, MergeUsesLastEditForEachKey) {
    VersionHistory h(LanguageBuilder().add(integerFeature()).build());
    LanguageReflection r(h);
    auto left = r.set(0, "int", "size", 8);
    auto right = r.set(0, "int", "size", 16);
    auto later = h.fork(left, {{"other", feature("other")}});
    auto merged = h.merge(right, later);
    CHECK(h.get(merged).parents == std::vector<VersionId>({right, later}));
    CHECK_EQ(h.revision(merged, "int").introducedIn, right);
    CHECK_EQ(std::any_cast<std::size_t>(r.get(merged, "int", "size")), 16u);
    CHECK_EQ(std::any_cast<std::size_t>(r.get(left, "int", "size")), 8u);
    CHECK(h.resolve(merged).features().contains("other"));
}

TEST(LanguageHistory, RepeatedMergeDoesNotRefreshTimestamps) {
    VersionHistory h(LanguageBuilder().add(integerFeature()).build());
    LanguageReflection r(h);
    auto a = r.set(0, "int", "bits", 16);
    auto b = r.set(0, "int", "bits", 48);
    auto imported = h.merge(0, a);
    auto result = h.merge(b, imported);
    CHECK_EQ(h.revision(result, "int").introducedIn, b);
}

TEST(LanguageHistory, IdenticalEditsHaveDistinctRevisionsWithSharedRules) {
    VersionHistory history(standardLanguage());
    LanguageReflection r(history);
    auto first = r.set(0,"int","bits",40);
    auto pinned = history.prepare(first);
    auto second = r.set(0,"int","bits",40);
    CHECK(first != second);
    CHECK(&pinned->rules() == &history.prepare(second)->rules());
    CHECK(history.revision(first,"int") != history.revision(second,"int"));
    CHECK_EQ(history.prepare(second)->version(), second);
    auto third = r.set(0, "int", "size", 8);
    CHECK_EQ(history.prepare(third)->rules().types().requirePrimitive("int").bits, 64u);
}
