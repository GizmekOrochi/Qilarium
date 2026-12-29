/// @file CallFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, LexicalFrameDoesNotSeeCallerLocals) {
    Session s{};
    CHECK_EQ(s.run("int x=4; int f(){return x;} int g(){int x=44;return f();} g();").asInt(), 4);
    CHECK(s.fails("void bad(){break;} while(true){bad();}", "outside"));
}

TEST(CallFeature, NestedArgumentOrder) {
    programs::integer(R"(int pack(int a,int b){return 10*a+b;} int i=0;pack(++i,++i);)", 12);
}

TEST(CallFeature, ByValueStruct) {
    programs::integer(R"(struct P{int x;};void f(P p){p.x=2;}P a={1};f(a);a.x;)", 1);
}

TEST(CallFeature, ByPointer) {
    programs::integer(R"(void triple(int *n){*n*=3;} int x=4;triple(&x);x;)", 12);
}

TEST(CallFeature, UnknownCallee) {
    programs::rejects(R"(unknown(1);)", "Unknown function");
}

TEST(CallFeature, TooManyArguments) {
    programs::rejects(R"(int f(int x){return x;}f(1,2);)", "Expected 1 argument");
}
