/// @file WhileFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, WhileDoAndNestedTransfer) {
    Session s{};
    CHECK_EQ(s.run("int x=0;while(x<3)x++;do{x*=2;}while(x<10);x;").asInt(), 12);
    CHECK_EQ(s.run("int f(){for(int i=0;i<10;i++){while(true){return i+4;}}} f();").asInt(), 4);
    CHECK(s.fails("continue;", "continue outside a loop"));
    CHECK(s.fails("break;", "break outside a loop or switch"));
}

TEST(WhileFeature, PretestSkipsBody) {
    programs::integer(R"(int n=0;while(false)n++;n;)", 0);
}

TEST(WhileFeature, SingleStatement) {
    programs::integer(R"(int n=0;while(n<4) ++n;n;)", 4);
}

TEST(WhileFeature, BodyScopePerIteration) {
    programs::integer(R"(int n=0;while(n<3){int i=1;n+=i;}n;)", 3);
}

TEST(WhileFeature, StopsOnReturn) {
    programs::integer(R"(int f(){while(true){return 2;}} f();)", 2);
}
