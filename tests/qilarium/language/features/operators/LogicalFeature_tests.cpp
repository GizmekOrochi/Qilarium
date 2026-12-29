/// @file LogicalFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, ShortCircuitAndConditional) {
    Session s{};
    CHECK_EQ(s.run("int n=0; false && n++; true || n++; true ? ++n : 1/0; n;").asInt(), 1);
    CHECK(s.run("false || 1<2 && 2<=2 && 3>=2 && 4>2 && 1!=0;").asBool());
    CHECK_EQ(s.run("false ? 1 : true ? 2 : 3;").asInt(), 2);
}

TEST(LogicalFeature, SkipRightAnd) {
    programs::boolean(R"(false && (1/0);)", false);
}

TEST(LogicalFeature, SkipRightOr) {
    programs::boolean(R"(true || (1/0);)", true);
}

TEST(LogicalFeature, NotBeforeAnd) {
    programs::boolean(R"(!false && true;)", true);
}

TEST(LogicalFeature, AndBeforeOr) {
    programs::boolean(R"(true || false && false;)", true);
}

TEST(LogicalFeature, EvaluateRightOnce) {
    programs::integer(R"(int i=0;true && ++i; i;)", 1);
}
