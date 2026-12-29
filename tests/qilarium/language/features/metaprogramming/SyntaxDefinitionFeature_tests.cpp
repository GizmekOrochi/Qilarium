/// @file SyntaxDefinitionFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, StreamInputChangesAvailableGrammar) {
    Session s{};
    std::istringstream input{"false\ntrue\n"};
    s.vm->setInput(input);
    CHECK(s.fails(R"(if(input()){language.grammar.add("repeat");} repeat 2 times {;})", "Expected semicolon"));
    CHECK_EQ(s.run(R"(int x=0;if(input()){language.grammar.add("repeat");} repeat 2 times {x++;} x;)").asInt(), 2);
    CHECK(s.fails("input();", "End of input"));
}

TEST(QilariumReflection, NewInfixIsParsedOnlyAfterInstallation) {
    Session s{};
    CHECK(s.fails("3@@4;", "Unexpected character"));
    CHECK_EQ(
        s.run(R"(
        int times(int x,int y){return x*y;}
        language.infix("@@",80,times);
        1+2@@3;
    )")
            .asInt(),
        7);
    CHECK(throws([&] { s.vm->run(sourceOf("1@@2;"), 0); }));
}

TEST(QilariumReflection, KeywordAliasesAndCustomStatement) {
    Session s{};
    CHECK_EQ(
        s.run(R"(
        int total=0;
        void inc(int n){total+=n;}
        language.grammar.alias("when","if");
        language.grammar.add("increase","inc");
        when(true){increase 5;}
        total;
    )")
            .asInt(),
        5);
}

TEST(SyntaxDefinitionFeature, NegativeRepeat) {
    programs::integer(R"(language.grammar.add("repeat");int n=0;repeat -2 times{n++;}n;)", 0);
}

TEST(SyntaxDefinitionFeature, UnlessAlias) {
    programs::integer(R"(language.grammar.alias("unless","unless"); int n=0;unless(false){n=3;}n;)", 3);
}

TEST(SyntaxDefinitionFeature, InfixBindsLeft) {
    programs::integer(R"(int sub(int x,int y){return x-y;}language.infix("@@",68,sub);9@@4@@2;)", 3);
}

TEST(SyntaxDefinitionFeature, RejectBadPrecedence) {
    programs::rejects(R"(int op(int x,int y){return x*y;}language.infix("@@",0,op);)", "Precedence");
}

TEST(SyntaxDefinitionFeature, InvalidInfixName) {
    programs::rejects(R"(int op(int x,int y){return x*y;}language.infix("bad",50,op);)", "Invalid infix");
}
