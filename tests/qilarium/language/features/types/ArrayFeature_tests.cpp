/// @file ArrayFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, ArraysCopiedAndBoundsChecked) {
    Session s{};
    CHECK_EQ(s.run("int a[4]={1,2,3}; int b[]=a; b[1]=7; a[1]+b[1]+a[3];").asInt(), 9);
    CHECK_EQ(s.run("len(a);").asInt(), 4);
    CHECK_EQ(s.run("sizeof(a);").asInt(), 16);
    CHECK(s.fails("a[-1];", "Negative index"));
    CHECK(s.fails("b[4];", "Index 4 out of bounds for length 4"));
    CHECK(s.fails("int c[1]={1,2};", "Too many initializers"));
    CHECK(s.fails("int d[-2];", "Invalid array length"));
}

TEST(ArrayFeature, InferLength) {
    programs::integer(R"(int a[]={3,4,5}; a.length;)", 3);
}

TEST(ArrayFeature, ZeroFillTail) {
    programs::integer(R"(int a[3]={9}; a[2];)", 0);
}

TEST(ArrayFeature, CopyChecksDeclaredLength) {
    programs::rejects(R"(int a[]={1,2}; int b[3]=a;)", "length mismatch");
}

TEST(ArrayFeature, AddressOfElement) {
    programs::integer(R"(int a[3]; int *p=&a[2]; *p=19; a[2];)", 19);
}

TEST(ArrayFeature, RejectsOversize) {
    programs::rejects(R"(int a[1000001];)", "array length");
}

TEST(ArrayFeature, RejectsEmptyUnbounded) {
    programs::rejects(R"(int a[];)", "array length");
}
