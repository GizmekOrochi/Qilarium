/// @file FunctionFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, FunctionsRecursionAndFunctionValues) {
    Session s{};
    CHECK_EQ(s.run("int fact(int n){if(n<2)return 1;return n*fact(n-1);} function f=fact; f(6);").asInt(), 720);
    CHECK(s.fails("f();", "Expected 1 argument(s)"));
    CHECK(s.fails("int bad(){int x=3;} bad();", "without a return"));
    CHECK(s.fails("void bad2(){return 1;} bad2();", "Cannot convert V0::int to V0::void"));
    CHECK(s.fails("int loop(){return loop();} loop();", "limit"));
    CHECK_EQ(s.run("fact(3);").asInt(), 6);
}

TEST(FunctionFeature, RecurseFibonacci) {
    programs::integer(R"(int fib(int n){if(n<2)return n;return fib(n-1)+fib(n-2);} fib(10);)", 55);
}

TEST(FunctionFeature, DuplicateParameters) {
    programs::rejects(R"(int add(int x,int x){return x+x;})", "Duplicate parameter");
}

TEST(FunctionFeature, DuplicateFunction) {
    programs::rejects(R"(int f(){return 1;} int f(){return 2;})", "Duplicate function");
}

TEST(FunctionFeature, ParametersAreLocal) {
    programs::integer(R"(int x=7;void f(int x){x=42;}f(x); x;)", 7);
}

TEST(FunctionFeature, UncalledBodyStaysDeferred) {
    programs::integer(R"(void future(){???;}4;)", 4);
}
