/// @file VoidFeature_tests.cpp
#include "support/Programs.hpp"

TEST(VoidFeature, EmptyReturnStopsBody) {
    programs::integer(R"(int n=7; void done(){return;n=3;} done(); n;)", 7);
}

TEST(VoidFeature, ImplicitVoidReturn) {
    programs::output(R"(void hello(){print("ok");} hello();)", "ok\n");
}

TEST(VoidFeature, RejectsVoidStorage) {
    programs::rejects(R"(void x;)", "cannot be void");
}

TEST(VoidFeature, CannotInferVoidVariable) {
    programs::rejects(R"(void f(){} auto x=f();)", "Cannot store void");
}
