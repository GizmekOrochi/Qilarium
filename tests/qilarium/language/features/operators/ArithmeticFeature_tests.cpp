/// @file ArithmeticFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, ArithmeticAndPrecedence) {
    Session s{};
    CHECK_EQ(s.run("1 + 2 * 3 - 10 / 2;").asInt(), 2);
    CHECK_EQ(s.run("2 * (3+4) % 5;").asInt(), 4);
    CHECK_EQ(s.run("int x=1,y=4; x=y=9; x+y;").asInt(), 18);
    CHECK_EQ(s.run("x *= 3; x /= 2; x %= 10; x;").asInt(), 3);
}

TEST(QilariumExecution, RejectNumericOverflowWithoutHostOverflow) {
    Session s{};
    CHECK_EQ(s.run("-2147483648;").asInt(), -2147483647 - 1);
    CHECK(s.fails("2147483647+1;", "overflow"));
    CHECK(s.fails("2147483648;", "Integer overflow for V0::int"));
    CHECK(s.fails("3/0;", "Division by zero"));
    CHECK(s.fails("1%0;", "Division by zero"));
    CHECK(s.fails("1.0/0.0;", "Division by zero"));
    CHECK_EQ(s.run("language.types.int.size=8; 4000000000*2;").asInt64(), 8000000000LL);
    CHECK(s.fails("-9223372036854775808/-1;", "Division overflow"));
    CHECK(s.fails("9223372036854775807+1;", "Invalid or overflowing integer operation +"));
    CHECK(s.fails("9223372036854775807*2;", "Invalid or overflowing integer operation *"));
}

TEST(QilariumExecution, NarrowIntRejectsNonRepresentableValues) {
    Session s{};
    s.run("language.types.int.bits=8; int x=127;");
    CHECK(s.fails("++x;", "Integer overflow for V1::int"));
    CHECK_EQ(s.run("x;").asInt(), 127);
    CHECK_EQ(s.run("-128;").asInt(), -128);
}

TEST(QilariumReflection, OrderedOverloadsAreIndependent) {
    Session s{};
    s.run(R"(
        int a=5; language.types.int.size=8; int b=10;
        int oldLeft(V0::int x,int y){return y*2;}
        int newLeft(int x,V0::int y){return x*3;}
        language.operators.add("+","V0::int","int",oldLeft);
    )");
    CHECK_EQ(s.run("a+b;").asInt(), 20);
    CHECK(s.fails("b+a;", "No operator for V1::int + V0::int"));
    CHECK_EQ(s.run(R"(language.operators.add("+","int","V0::int","newLeft"); b+a;)").asInt(), 30);
}

TEST(QilariumReflection, ChangePrecedenceInvalidatesExpressionCache) {
    Session s{};
    CHECK_EQ(s.run("1+2<<1;").asInt(), 6);
    s.run(R"(language.features.arithmetic.precedence=40;)");
    CHECK_EQ(s.run("1+2<<1;").asInt(), 5);
}

TEST(ArithmeticFeature, TruncatingSignedDivision) {
    programs::integer(R"(-7/3;)", -2);
}

TEST(ArithmeticFeature, SignedRemainder) {
    programs::integer(R"(-7%3;)", -1);
}

TEST(ArithmeticFeature, LeftAssociativity) {
    programs::integer(R"(12-5-2;)", 5);
}

TEST(ArithmeticFeature, MultiplicationBindsBeforeAddition) {
    programs::integer(R"(1+3*4;)", 13);
}

TEST(ArithmeticFeature, NestedUnary) {
    programs::integer(R"(-(-7);)", 7);
}

TEST(ArithmeticFeature, DivisionOverflowAfterPromotion) {
    programs::rejects(R"(-2147483648 / -1;)", "overflow");
}

TEST(ArithmeticFeature, MultiplyPastIntMax) {
    programs::rejects(R"(50000*50000;)", "overflow");
}

TEST(QilariumReflection, RejectsWrongDiagnosticForMixedRevisions) {
    Session s{};
    s.run("int a=1; language.types.int.size=8; int b=2;");
    const auto expected{"No operator for V1::int + V0::int"};
    CHECK(s.fails("b+a;", expected));
    try {
        s.fails("b+typo;", expected);
    } catch (const tester::Failure &error) {
        CHECK(std::string_view{error.what()}.find("Unknown name typo") != std::string_view::npos);
        return;
    }
    throw tester::Failure("The wrong diagnostic was accepted");
}
