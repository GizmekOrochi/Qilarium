/// @file IncrementFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, PrefixPostfixAndBitwise) {
    Session s{};
    CHECK_EQ(s.run("int n=1; int x=n++; x+ ++n;").asInt(), 4);
    CHECK_EQ(s.run("int mask=1<<4; mask|=3; mask^=1; mask>>1;").asInt(), 9);
    CHECK_EQ(s.run("(~1 & 7) + (4 ^ 2);").asInt(), 12);
    CHECK(s.fails("1<<32;", "Invalid shift count"));
    CHECK(s.fails("2>>-1;", "Invalid shift count"));
}

TEST(IncrementFeature, PostfixReturnsPrior) {
    programs::integer(R"(int i=4; i++;)", 4);
}

TEST(IncrementFeature, PrefixReturnsNext) {
    programs::integer(R"(int i=4; ++i;)", 5);
}

TEST(IncrementFeature, DecrementStoredValue) {
    programs::integer(R"(int i=4;i--;--i;i;)", 2);
}

TEST(IncrementFeature, IndexedIncrement) {
    programs::integer(R"(int a[]={5};a[0]++;a[0];)", 6);
}

TEST(IncrementFeature, PostfixCannotWriteLiteral) {
    programs::rejects(R"(4++;)", "lvalue");
}
