/// @file MemberAccessFeature_tests.cpp
#include "support/Programs.hpp"

TEST(MemberAccessFeature, PointerMemberUpdate) {
    programs::integer(R"(struct P{int x;};P p={1};P *q=&p;q->x=42; p.x;)", 42);
}

TEST(MemberAccessFeature, StringLength) {
    programs::integer(R"(string name="test"; name.length;)", 4);
}

TEST(MemberAccessFeature, MissingMember) {
    programs::rejects(R"(struct P{int x;}; P p; p.y;)", "Unknown property");
}

TEST(MemberAccessFeature, ExpiredArrow) {
    programs::rejects(R"(struct P{int x;};P *p=null;p->x;)", "null reference");
}
