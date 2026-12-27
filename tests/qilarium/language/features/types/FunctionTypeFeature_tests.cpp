/// @file FunctionTypeFeature_tests.cpp
#include "support/Programs.hpp"

TEST(FunctionTypeFeature, PassAsArgument) {
    programs::integer(R"(int step(int x){return x+1;} int apply(function f,int n){return f(n);} apply(step,9);)", 10);
}

TEST(FunctionTypeFeature, RebindFunction) {
    programs::integer(R"(int one(){return 1;} int two(){return 2;} function f=one; f=two; f();)", 2);
}

TEST(FunctionTypeFeature, RejectsNonCallable) {
    programs::rejects(R"(int value=2; value();)", "callable");
}

TEST(FunctionTypeFeature, IndirectArityChecked) {
    programs::rejects(R"(int id(int n){return n;} function f=id; f(1,2);)", "argument");
}
