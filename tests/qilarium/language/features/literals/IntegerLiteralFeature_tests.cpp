/// @file IntegerLiteralFeature_tests.cpp
#include "support/Programs.hpp"

TEST(IntegerLiteralFeature, DecimalZero) {
    programs::integer(R"(0;)", 0);
}

TEST(IntegerLiteralFeature, IntMax) {
    programs::integer(R"(2147483647;)", 2147483647);
}

TEST(IntegerLiteralFeature, IntMin) {
    programs::integer(R"(-2147483648;)", -2147483648);
}

TEST(IntegerLiteralFeature, RejectsOutOfRange) {
    programs::rejects(R"(2147483648;)", "overflow");
}

TEST(IntegerLiteralFeature, TooManyDigits) {
    programs::rejects(R"(99999999999999999999999999999999;)", "Invalid number");
}
