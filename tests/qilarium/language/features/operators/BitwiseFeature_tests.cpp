/// @file BitwiseFeature_tests.cpp
#include "support/Programs.hpp"

TEST(BitwiseFeature, MaskLowNibble) {
    programs::integer(R"(173 & 15;)", 13);
}

TEST(BitwiseFeature, OrXorPrecedence) {
    programs::integer(R"(1 | 2 ^ 4;)", 7);
}

TEST(BitwiseFeature, ComplementSigned) {
    programs::integer(R"(~12;)", -13);
}

TEST(BitwiseFeature, ShiftAfterAddition) {
    programs::integer(R"(1<<1+2;)", 8);
}

TEST(BitwiseFeature, ShiftByNegative) {
    programs::rejects(R"(2<<-1;)", "shift count");
}

TEST(BitwiseFeature, OverflowLeft) {
    programs::rejects(R"(1<<31;)", "overflow");
}

TEST(BitwiseFeature, ShiftCompound) {
    programs::integer(R"(int x=1; x<<=5; x>>=3; x;)", 4);
}
