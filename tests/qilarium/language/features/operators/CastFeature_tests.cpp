/// @file CastFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, LiteralsAndCasts) {
    Session s{};
    CHECK_NEAR(s.run("float f=1.5; double d=2; f*d;").asFloat(), 3.0, 0.00001);
    CHECK_EQ(s.run("(int)(f*5);").asInt(), 7);
    CHECK_EQ(s.run("int(3.9);").asInt(), 3);
    CHECK_EQ(s.run("char a='A'; a+1;").asInt(), 66);
    CHECK_EQ(s.run(R"('\n';)").asInt(), 10);
    CHECK_EQ(s.run(R"(string t="foo"+"bar"; t.length;)").asInt(), 6);
    CHECK_EQ(s.run("t[1];").asInt(), 111);
    CHECK(s.run("!false && bool(1);").asBool());
}

TEST(CastFeature, TruncateNegative) {
    programs::integer(R"((int)-3.99;)", -3);
}

TEST(CastFeature, WidenInteger) {
    programs::decimal(R"((float)8;)", 8.0);
}

TEST(CastFeature, ToBoolean) {
    programs::boolean(R"((bool)11;)", true);
}

TEST(CastFeature, BooleanToInteger) {
    programs::integer(R"(int(true);)", 1);
}

TEST(CastFeature, ToString) {
    programs::text(R"(string(42);)", "42");
}

TEST(CastFeature, RejectsUnrepresentableFloat) {
    programs::rejects(R"((int)999999999999999999999.0;)", "integer cast");
}
