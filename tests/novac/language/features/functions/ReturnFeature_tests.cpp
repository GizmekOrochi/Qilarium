/// @file ReturnFeature_tests.cpp
#include "support/Programs.hpp"

TEST(ReturnFeature, BreakNestedScopes) {
    programs::integer(R"(int f(){{{return 8;}} return 0;}f();)", 8);
}

TEST(ReturnFeature, EarlyExitFor) {
    programs::integer(R"(int f(){for(int i=1;i<9;i++){if(i==4)return i;}return 0;} f();)", 4);
}

TEST(ReturnFeature, VoidMismatch) {
    programs::rejects(R"(int f(){return;} f();)", "Cannot convert");
}

TEST(ReturnFeature, MissingReturn) {
    programs::rejects(R"(float f(){} f();)", "without a return");
}

TEST(ReturnFeature, TopLevelReturn) {
    programs::integer(R"(return 21; unknown();)", 21);
}
