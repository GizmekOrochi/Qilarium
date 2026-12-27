/// @file LanguageReflection_tests.cpp
#include "support/Language.hpp"
using namespace language_tests;

TEST(LanguageHistory, ReflectionIsCopyOnWrite) {
    VersionHistory h(standardLanguage());
    LanguageReflection r(h);
    auto names = r.get(0, "int");
    CHECK(std::find(names.begin(), names.end(), "bits") != names.end());
    auto id = r.set(0, "int", "size", 8);
    CHECK_EQ(std::any_cast<std::size_t>(r.get(0, "int", "bits")), 32u);
    CHECK_EQ(std::any_cast<std::size_t>(r.get(id, "int", "bits")), 64u);
    CHECK_EQ(h.prepare(id)->rules().types().requirePrimitive("int").bits, 64u);
    CHECK_EQ(h.get(id).delta.size(), 1u);
    CHECK_EQ(h.get(id).parents.at(0), 0u);
}
