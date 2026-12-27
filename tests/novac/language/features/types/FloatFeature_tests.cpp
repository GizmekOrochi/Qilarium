/// @file FloatFeature_tests.cpp
#include "support/Programs.hpp"

TEST(FloatFeature, DefaultIsFloatingZero) {
    programs::decimal(R"(float x; x;)", 0);
}

TEST(FloatFeature, MixedDivision) {
    programs::decimal(R"(5 / 2.0;)", 2.5);
}

TEST(FloatFeature, DoubleAliasSharesStorage) {
    programs::decimal(R"(double d=1.5; float f=d; f+=0.25; f;)", 1.75);
}

TEST(FloatFeature, Remainder) {
    programs::decimal(R"(5.25%2.0;)", 1.25);
}

TEST(FloatFeature, RejectsShift) {
    programs::rejects(R"(1.5<<2;)", "Invalid floating");
}
