/// @file VariableFeature_tests.cpp
#include "support/Programs.hpp"

TEST(VariableFeature, CommaDeclaratorsShareScope) {
    programs::integer(R"(int a=4,b=a+2; a+b;)", 10);
}

TEST(VariableFeature, InferFloating) {
    programs::decimal(R"(auto x=1.75;x;)", 1.75);
}

TEST(VariableFeature, DuplicateInSameScope) {
    programs::rejects(R"(int value=1;int value=2;)", "Duplicate variable");
}

TEST(VariableFeature, UnknownBinding) {
    programs::rejects(R"(missing+1;)", "Unknown name");
}

TEST(VariableFeature, NoInferenceWithoutValue) {
    programs::rejects(R"(auto x;)", "Initializer required");
}
