/// @file HistoricalAccessFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumReflection, HistoricalFunctionUsesCurrentSignatureAndOperator) {
    Session s{};
    s.run(R"(
        int add(int a,int b){return a+b;}
        int multiply(int a,int b){return a*b;}
        language.types.int.size=8;
        language.operators.replace("+","multiply");
    )");
    CHECK_EQ(s.run("V0::functions::add(10,20);").asInt(), 200);
    CHECK_EQ(s.run("V0::operators::add(10,20);").asInt(), 30);
    CHECK_EQ(s.run("V0::interpret(\"return 10+20;\");").asInt(), 30);
    CHECK_EQ(s.vm->version(), 2u);
}

TEST(QilariumReflection, HistoricalAssignRecoversFromDisabledAssignment) {
    Session s{};
    s.run(R"(int x=1; language.operators.replace("=",false);)");
    CHECK(s.fails("x=3;", "disabled"));
    CHECK_EQ(s.run("V0::operators::assign(x,42); x;").asInt(), 42);
    s.run("V0::operators::assign(language.features.assignment.enabled,true);");
    CHECK_EQ(s.run("x=9;").asInt(), 9);
}

TEST(HistoricalAccessFeature, RootRemainsReadable) {
    programs::integer(R"(language.types.int.bits=16;V0::types::int.bits;)", 32);
}

TEST(HistoricalAccessFeature, RootAssignWhileDisabled) {
    programs::integer(R"(int n=0;language.operators.replace("=",false);V0::operators::assign(n,9);n;)", 9);
}

TEST(HistoricalAccessFeature, RootOperatorAfterOverride) {
    programs::integer(
        R"(int mul(int a,int b){return a*b;}language.operators.replace("+",mul);V0::operators::add(2,3);)", 5);
}

TEST(HistoricalAccessFeature, UnknownHistoricalVersion) {
    programs::rejects(R"(V999::types::int;)", "Unknown version");
}

TEST(HistoricalAccessFeature, LongTypeNameCanStillDeclareAVariable) {
    programs::integer(R"(V0::types::int x=4; x;)", 4);
}

TEST(HistoricalAccessFeature, SingularTypeNameSyntax) {
    programs::integer(R"(V0::type::int x=2; x;)", 2);
}
