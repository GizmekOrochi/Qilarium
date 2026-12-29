/// @file PointerFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, PointerLifetimeAndMutation) {
    Session s{};
    CHECK_EQ(s.run("int x=7; int *p=&x; *p+=2; x;").asInt(), 9);
    CHECK(s.run("p==&x;").asBool());
    CHECK(s.run("int *q=null; q==nullptr;").asBool());
    CHECK(s.fails("*q;", "Dangling or null reference"));
    CHECK(s.fails("int *r=null; {int y=8; r=&y;} *r;", "Dangling"));
    CHECK(s.fails("&(1+2);", "Expected addressable variable"));
}

TEST(PointerFeature, DefaultNull) {
    programs::boolean(R"(int *p; p==null;)", true);
}

TEST(PointerFeature, AliasMutation) {
    programs::integer(R"(int n=4; int *a=&n; int *b=a; *b+=2; *a;)", 6);
}

TEST(PointerFeature, CompareDistinctCells) {
    programs::boolean(R"(int a=1,b=1; &a!=&b;)", true);
}

TEST(PointerFeature, NullCannotBeWritten) {
    programs::rejects(R"(int *p=null; *p=1;)", "null reference");
}

TEST(PointerFeature, PointerToConstStaysProtected) {
    programs::rejects(R"(const int x=7;int *p=&x; *p=4;)", "constant");
}

TEST(PointerFeature, ReturnLocalDoesNotExtendLifetime) {
    programs::rejects(R"(int *bad(){int local=1;return &local;} int *p=bad(); *p;)", "Dangling");
}
