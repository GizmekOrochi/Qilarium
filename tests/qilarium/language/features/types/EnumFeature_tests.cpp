/// @file EnumFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, EnumAndAlias) {
    Session s{};
    CHECK(s.run("enum Color { Red=3, Blue }; Color c=Blue; c!=Red;").asBool());
    CHECK_EQ(s.run("typedef int Count; Count n=4; n+2;").asInt(), 6);
    CHECK(s.fails("Red=Blue;", "Cannot write to a constant"));
}

TEST(EnumFeature, ImplicitOrdinal) {
    programs::integer(R"(enum E{A,B,C}; C;)", 2);
}

TEST(EnumFeature, ExplicitReset) {
    programs::integer(R"(enum E{A=2,B=10,C}; C;)", 11);
}

TEST(EnumFeature, DuplicateEnumerator) {
    programs::rejects(R"(enum E{A=1,A=2};)", "Duplicate enumerator");
}

TEST(EnumFeature, CannotReassignMember) {
    programs::rejects(R"(enum E{A,B}; A=B;)", "constant");
}

TEST(EnumFeature, SwitchOnEnum) {
    programs::integer(R"(enum E{A,B};switch(B){case A:return 1;case B:return 2;}return 0;)", 2);
}
