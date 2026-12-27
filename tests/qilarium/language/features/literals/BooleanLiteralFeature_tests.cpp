/// @file BooleanLiteralFeature_tests.cpp
#include "support/Programs.hpp"

TEST(BooleanLiteralFeature, TrueIsBoolean) {
    programs::boolean(R"(true;)", true);
}

TEST(BooleanLiteralFeature, FalseIsBoolean) {
    programs::boolean(R"(false;)", false);
}

TEST(BooleanLiteralFeature, PrefixOfIdentifier) {
    programs::integer(R"(int trueCount=8;trueCount;)", 8);
}

TEST(BooleanLiteralFeature, ConditionWithFalse) {
    programs::integer(R"(if(false)return 5; return 6;)", 6);
}
