/// @file ScopeFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, ScopeAndConstantsRecoverAfterErrors) {
    Session s{};
    CHECK_EQ(s.run("int x=1; { int x=9; x++; } x;").asInt(), 1);
    CHECK(s.fails("{ int temp=1; temp=2/0; }", "Division by zero"));
    CHECK(s.fails("temp;", "Unknown name temp"));
    CHECK(s.fails("const int c=3; c=2;", "constant"));
    CHECK(s.fails("int x=9;", "Duplicate variable x"));
    CHECK(s.fails("const int z;", "Initializer required"));
    CHECK_EQ(s.run("c+x;").asInt(), 4);
}

TEST(ScopeFeature, ThreeNestedLevels) {
    programs::output(R"(int x=1;{int x=2;{int x=3;print(x);}print(x);}print(x);)", "3\n2\n1\n");
}

TEST(ScopeFeature, InnerAssignmentEscapes) {
    programs::integer(R"(int x=4;{x+=3;}x;)", 7);
}

TEST(ScopeFeature, BlockLocalExpires) {
    programs::rejects(R"({int value=8;}value;)", "Unknown name");
}

TEST(ScopeFeature, LoopInitializerExpires) {
    programs::rejects(R"(for(int k=0;k<2;k++){} k;)", "Unknown name");
}
