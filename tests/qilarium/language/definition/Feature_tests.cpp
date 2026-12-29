/// @file Feature_tests.cpp
#include "support/Language.hpp"

using namespace language_tests;

TEST(LanguageHistory, RepeatedCustomInstallersAreNotSkipped) {
    int calls{};
    auto f{feature("plugin")};
    f.install = [&](BuildContext &, const controllers::EngineFeature &) {
        ++calls;
    };
    VersionHistory history{LanguageBuilder().add(integerFeature()).add(f).build()};
    LanguageReflection r{history};
    r.set(0, "int", "bits", 40);
    r.set(0, "int", "bits", 40);
    CHECK_EQ(calls, 3);
}
