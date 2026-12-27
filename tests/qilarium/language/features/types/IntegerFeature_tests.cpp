/// @file IntegerFeature_tests.cpp
#include "support/Programs.hpp"

TEST(IntegerFeature, DefaultIsZero) {
    programs::integer(R"(int n; n;)", 0);
}

TEST(IntegerFeature, SmallestSignedByte) {
    programs::integer(R"(language.types.int.bits=8; -128;)", -128);
}

TEST(IntegerFeature, ByteRejectsLargeMagnitude) {
    programs::rejects(R"(language.types.int.bits=8; -129;)", "overflow");
}

TEST(IntegerFeature, WideProduct) {
    programs::integer(R"(language.types.int.size=8; 2000000000*3;)", 6000000000);
}

TEST(IntegerFeature, SizeOfHistoricalBinding) {
    programs::integer(R"(int n=9; language.types.int.bits=16; sizeof(n);)", 4);
}
