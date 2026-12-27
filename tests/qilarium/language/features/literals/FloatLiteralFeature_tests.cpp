/// @file FloatLiteralFeature_tests.cpp
#include "support/Programs.hpp"

TEST(FloatLiteralFeature, Fraction) {
    programs::decimal(R"(0.125;)", 0.125);
}

TEST(FloatLiteralFeature, LeadingMinus) {
    programs::decimal(R"(-3.5;)", -3.5);
}

TEST(FloatLiteralFeature, LiteralInArray) {
    programs::decimal(R"(float a[]={1.25,2.75}; a[1];)", 2.75);
}

TEST(FloatLiteralFeature, NumericPromotion) {
    programs::decimal(R"(1.25*2;)", 2.5);
}
