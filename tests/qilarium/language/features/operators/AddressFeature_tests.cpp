/// @file AddressFeature_tests.cpp
#include "support/Programs.hpp"

TEST(AddressFeature, ReferenceRoundTrip) {
    programs::integer(R"(int a=19; *(&a);)", 19);
}

TEST(AddressFeature, DoubleIndirect) {
    programs::integer(R"(int n=7; int *p=&n; int **q=&p; **q=9; n;)", 9);
}

TEST(AddressFeature, AddressOfExpressionRejected) {
    programs::rejects(R"(int n=1;&(n+1);)", "addressable");
}

TEST(AddressFeature, NullDereferenceRejected) {
    programs::rejects(R"(int *p=nullptr;*p;)", "null reference");
}
