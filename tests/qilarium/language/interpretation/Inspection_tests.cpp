/// @file Inspection_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/language/interpretation/Inspection.hpp>

#include <qilarium/language/Language.hpp>

using namespace qilarium::language;

namespace {

Inspection analyze(std::string text) {
    static VersionHistory history{standardLanguage()};
    return inspect({"id", "probe.qlm", std::move(text)}, *history.prepare(0));
}

} // namespace

TEST(Inspection, EmptyProgramHasNoStatements) {
    auto tree{analyze(" /* nothing */\n// skip")};
    CHECK(tree.root.children.empty());
    CHECK_EQ(tree.deferred, 0u);
}

TEST(Inspection, ExpressionTreeRespectsEnginePrecedence) {
    auto tree{analyze("return 2+3*4;")};
    auto &add{tree.root.children.at(0).children.at(0)};
    CHECK_EQ(add.value, "+");
    CHECK_EQ(add.children.at(1).value, "*");
    CHECK_EQ(add.children.at(1).children.at(0).value, "int 3");
}

TEST(Inspection, SyntaxOnlyDoesNotDivideOrImport) {
    CHECK_EQ(analyze("int x=1/0; print(x); input(); import \"missing.qlm\";").deferred, 0u);
}

TEST(Inspection, DynamicStatementIsDeferred) {
    auto result{analyze(R"(language.grammar.add("repeat"); repeat 2 times { foo(); } int x=4;)")};
    CHECK_EQ(result.deferred, 1u);
    CHECK_EQ(result.root.children.at(1).kind, "Deferred");
    CHECK_EQ(result.root.children.at(2).kind, "Declaration");
}

TEST(Inspection, StaticPassDoesNotLeakTypeNames) {
    analyze("struct Pair{int value;}; Pair p;");
    CHECK(rejected([] { analyze("Pair p;"); }));
}

TEST(Inspection, BadExpressionInsideUncalledBody) {
    CHECK(rejected([] { analyze("void f(){\n int x=;\n}"); }, "probe.qlm:2:"));
}

TEST(Inspection, UnterminatedLexicalUnitsNeedMoreText) {
    CHECK(needsMoreInput("int f(){\n"));
    CHECK(needsMoreInput("/*"));
    CHECK(needsMoreInput("print(\"unfinished"));
    CHECK(!needsMoreInput("f(\"}\"); /* { */ // ("));
    CHECK(!needsMoreInput("char a='}';"));
}

TEST(Inspection, WrongClosingDelimiterIsNotContinuation) {
    CHECK(rejected<std::invalid_argument>([] { needsMoreInput("[)"); }));
    CHECK(rejected<std::invalid_argument>([] { needsMoreInput("}"); }));
}

TEST(Inspection, MalformedForHeader) {
    CHECK(rejected([] { analyze("for(int i=0;i<5){;}"); }, "for header"));
}

TEST(Inspection, SwitchLabelsRemainInSourceOrder) {
    auto ast{analyze("switch(1){case 0:break;case 1:break;default:;}")};
    auto &body{ast.root.children.at(0).children.at(1)};
    CHECK_EQ(body.children.at(0).kind, "Case");
    CHECK_EQ(body.children.at(2).kind, "Case");
    CHECK_EQ(body.children.at(4).kind, "Default");
}

TEST(Inspection, ContinueRequiresLoop) {
    CHECK(rejected([] { analyze("switch(2){default:continue;}"); }, "continue"));
}

TEST(Inspection, NestedFunctionDoesNotInheritLoop) {
    CHECK(rejected([] { analyze("while(true){void f(){break;}}"); }, "break"));
}

TEST(Inspection, DuplicateParameters) {
    CHECK(rejected([] { analyze("int f(int x,int x){return x;}"); }, "Duplicate"));
}

TEST(Inspection, ArraysAndPointers) {
    auto tree{analyze("int a[3]={1,2,3}; int *p=&a[0]; *p=4;")};
    CHECK_EQ(tree.root.children.size(), 3u);
    CHECK_EQ(tree.root.children.at(1).value, "int*");
}

TEST(Inspection, NestedElseAndEmptyFor) {
    auto tree{analyze("for(;;){if(x)if(y)break;else continue;else break;}")};
    CHECK_EQ(tree.root.children.at(0).children.size(), 4u);
}

TEST(Inspection, DuplicateStructField) {
    CHECK(rejected([] { analyze("struct P{int x;int x;};"); }, "Duplicate"));
}

TEST(Inspection, UnsupportedParameterTypeCodeGetsDiagnostic) {
    CHECK(rejected([] { analyze("void apply(code body){run(body);}"); }, "Unknown type code"));
}

TEST(Inspection, IgnoreCommentTextWhenTerminatingInput) {
    CHECK(inputState("1; // + 2") == InputState::Complete);
    CHECK(inputState("1 /* ; */") == InputState::NeedsTerminator);
    CHECK(inputState("/* nothing */") == InputState::Complete);
    CHECK(inputState("print(\";\") // ;") == InputState::NeedsTerminator);
}

TEST(Inspection, MultilineControlHeaders) {
    CHECK(needsMoreInput("do { foo(); } // while on next line"));
    CHECK(!needsMoreInput("do { foo(); }\nwhile(false);"));
    CHECK(needsMoreInput("if (true)"));
    CHECK(needsMoreInput("for (;;) /* body follows */"));
    CHECK(!needsMoreInput("while (false) {}"));
}

TEST(Inspection, BracesCanEndInitializersOrFunctionDefinitions) {
    CHECK(inputState("int a[2]={1,2}") == InputState::NeedsTerminator);
    CHECK(inputState("int f(){return 1;}") == InputState::Complete);
    CHECK(inputState("struct P{int x;}") == InputState::NeedsTerminator);
}

TEST(Inspection, ReservedFunctionNames) {
    CHECK(rejected([] { analyze("int if(){return 1;}"); }, "Reserved name if"));
    CHECK(rejected([] { analyze("void int(){}"); }, "Reserved name int"));
}

TEST(Inspection, HistoricDeclarationsAndPropertyReads) {
    for (auto spelling : {"V0::int", "V0::type::int", "V0::types::int"}) {
        auto tree{analyze(std::string(spelling) + " n=0;")};
        CHECK_EQ(tree.root.children.at(0).kind, "Declaration");
        CHECK_EQ(tree.root.children.at(0).value, "V0::int");
    }
    auto tree{analyze("V0::types::int.bits;")};
    CHECK_EQ(tree.root.children.at(0).kind, "Expression");
}
