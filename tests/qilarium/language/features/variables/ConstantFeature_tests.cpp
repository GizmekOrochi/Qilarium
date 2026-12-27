/// @file ConstantFeature_tests.cpp
#include "support/Programs.hpp"

TEST(ConstantFeature, LocalConstExpression) {
    programs::integer(R"(const int x=4;const int y=3*x; y;)", 12);
}

TEST(ConstantFeature, MissingInitializer) {
    programs::rejects(R"(const int n;)", "Initializer required");
}

TEST(ConstantFeature, ArrayDeepFreeze) {
    programs::rejects(R"(const int a[]={2};a[0]++;)", "constant");
}

TEST(ConstantFeature, MutableCopyOfConst) {
    programs::integer(R"(const int a=5;int b=a;b+=2; b;)", 7);
}
