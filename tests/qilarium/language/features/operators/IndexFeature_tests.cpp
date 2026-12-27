/// @file IndexFeature_tests.cpp
#include "support/Programs.hpp"

TEST(IndexFeature, FirstAndLast) {
    programs::integer(R"(int a[]={2,3};a[0]+a[1];)", 5);
}

TEST(IndexFeature, ComputedIndex) {
    programs::integer(R"(int a[]={1,4,9}; int i=0; a[++i];)", 4);
}

TEST(IndexFeature, StringByte) {
    programs::integer(R"("ABC"[2];)", 67);
}

TEST(IndexFeature, NegativeIndexRejected) {
    programs::rejects(R"(int a[3];a[-1];)", "Negative index");
}

TEST(IndexFeature, ScalarNotArray) {
    programs::rejects(R"(int value=5;value[0];)", "Expected array");
}
