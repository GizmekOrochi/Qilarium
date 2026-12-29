/// @file InterpretFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumReflection, InterpretRespectsSourceScope) {
    Session s{};
    CHECK_EQ(s.run(R"(int count=0; interpret("int a=4; count+=a; return count;");)").asInt(), 4);
    CHECK(s.fails("a;", "Unknown name a"));
    CHECK_EQ(s.run("count;").asInt(), 4);
}

TEST(InterpretFeature, ReturnInnerValue) {
    programs::integer(R"(interpret("2*3;");)", 6);
}

TEST(InterpretFeature, MutatesVisibleBindings) {
    programs::integer(R"(int n=1;interpret("n+=8;");n;)", 9);
}

TEST(InterpretFeature, NestedSourceLocalHidden) {
    programs::rejects(R"(interpret("int n=8;"); n;)", "Unknown name");
}

TEST(InterpretFeature, RootKeepsLayout) {
    programs::integer(R"(language.types.int.size=8;V0::interpret("sizeof(int);");)", 4);
}

TEST(InterpretFeature, NestedFailureIsRouted) {
    programs::rejects(R"(interpret("missing;");)", "<interpret>");
}
