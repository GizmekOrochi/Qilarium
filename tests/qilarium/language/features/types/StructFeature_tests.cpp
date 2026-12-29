/// @file StructFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, StructuresAndSubobjects) {
    Session s{};
    CHECK_EQ(
        s.run(R"(
        struct Point { int x; int y; };
        Point a={1,2}; Point b=a; Point *p=&b;
        p->x+=9;
        int *field=&a.y;
        a=b;
        *field=5;
        a.x+a.y+b.y;
    )")
            .asInt(),
        17);
    CHECK(s.fails("b.z=3;", "Unknown property z"));
    CHECK(s.fails("const Point c={3,4}; c.x++;", "Cannot write to a constant"));
}

TEST(QilariumExecution, StructLayoutRetainsOriginalSize) {
    Session s{};
    s.run("struct P{int x;int y;};P a={1,2};language.types.int.size=8;P b={3,4};");
    CHECK_EQ(s.run("sizeof(a);").asInt(), 8);
    CHECK_EQ(s.run("sizeof(b);").asInt(), 16);
}

TEST(QilariumReflection, IndirectStructureRevisions) {
    Session s{};
    s.run(R"(struct P{int x; int y;}; P old={1,2}; language.types.int.size=8; P fresh={3,4};)");
    CHECK_EQ(s.vm->program().typeOf("old").introducedIn, 1u);
    CHECK_EQ(s.vm->program().typeOf("fresh").introducedIn, 2u);
    CHECK_EQ(s.run("reflect(old.x).revision;").toString(), "V0::int");
    CHECK_EQ(s.run("reflect(fresh.x).revision;").toString(), "V2::int");
    CHECK(s.fails("old=fresh;", "Missing direct conversion from V2::P to V1::P"));
    CHECK(s.fails("old.x+fresh.y;", "No operator for V0::int + V2::int"));
}

TEST(StructFeature, NestedInitialization) {
    programs::integer(R"(struct P{int x;int y;};struct Box{P p;}; Box b={{3,4}}; b.p.x+b.p.y;)", 7);
}

TEST(StructFeature, PartialInitialization) {
    programs::integer(R"(struct P{int x;int y;}; P p={1};p.y;)", 0);
}

TEST(StructFeature, RejectsDuplicateField) {
    programs::rejects(R"(struct P{int a;int a;};)", "Duplicate field");
}

TEST(StructFeature, RejectsEmptyStructure) {
    programs::rejects(R"(struct Empty{};)", "Empty structure");
}

TEST(StructFeature, RejectsExcessFields) {
    programs::rejects(R"(struct P{int x;};P p={1,2};)", "Too many");
}

TEST(StructFeature, NestedConstProtection) {
    programs::rejects(R"(struct P{int x;};const P p={1};p.x=2;)", "constant");
}
