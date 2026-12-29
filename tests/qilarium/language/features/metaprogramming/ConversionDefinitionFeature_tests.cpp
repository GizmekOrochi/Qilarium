/// @file ConversionDefinitionFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumReflection, ExplicitDirectionalConversionAndNoChaining) {
    Session s{};
    s.run(R"(int a=10; language.types.int.size=8; int b=20; language.conversions.add("V0::int","int");)");
    CHECK_EQ(s.run("a+b;").asInt(), 30);
    CHECK_EQ(s.run("b+a;").asInt(), 30);
    CHECK_EQ(s.run("b=a;").asInt(), 10);
    CHECK(s.fails("a=b;", "Missing direct conversion from V1::int to V0::int"));
    s.run(R"(language.types.int.size=6;int c=2;language.conversions.add("V1::int","int");)");
    CHECK(s.fails("a+c;", "No operator"));
    CHECK_EQ(s.run("c+b;").asInt(), 12);
}

TEST(ConversionDefinitionFeature, ExplicitConversionWorks) {
    programs::integer(R"(int n=2;language.types.int.size=8;language.conversion("V0::int","int");(int)n;)", 2);
}

TEST(ConversionDefinitionFeature, CannotChainImplicitly) {
    programs::rejects(
        R"(int a=2;language.types.int.size=8;language.conversion("V0::int","int");language.types.int.size=6;language.conversion("V1::int","int");a+1;)",
        "No operator");
}

TEST(ConversionDefinitionFeature, ReverseNotImplied) {
    programs::rejects(
        R"(int n=4;language.types.int.size=8;language.conversions.add("V0::int","int");n=2;)", "Missing direct");
}

TEST(ConversionDefinitionFeature, RejectSelfMapping) {
    programs::rejects(R"(language.conversions.add("int","int");)", "Redundant");
}
