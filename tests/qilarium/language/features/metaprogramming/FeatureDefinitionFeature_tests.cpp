/// @file FeatureDefinitionFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumReflection, DefineRemoveAndReadHistoricalFeature) {
    Session s{};
    CHECK_EQ(
        s.run(
             R"(language.features.define("cfg","count",4);language.features.cfg.count+=3;language.features.cfg.count;)")
            .asInt(),
        7);
    s.run(R"(language.features.remove("cfg");)");
    CHECK(s.fails("language.features.cfg.count;", "Removed feature cfg"));
    CHECK_EQ(s.run("V1::features::cfg.count;").asInt(), 4);
    CHECK_EQ(s.run("V2::features::cfg.count;").asInt(), 7);
}

TEST(FeatureDefinitionFeature, CustomString) {
    programs::text(R"(language.features.define("theme","color","blue");language.features.theme.color;)", "blue");
}

TEST(FeatureDefinitionFeature, OldDefinitionSurvives) {
    programs::integer(
        R"(language.features.define("config","n",3);language.features.config.n=5;V1::features::config.n;)", 3);
}

TEST(FeatureDefinitionFeature, CannotReplaceByAdd) {
    programs::rejects(R"(language.features.add("int");)", "Duplicate feature");
}

TEST(FeatureDefinitionFeature, RejectOddPropertyList) {
    programs::rejects(R"(language.features.add("config","key");)", "property/value pairs");
}
