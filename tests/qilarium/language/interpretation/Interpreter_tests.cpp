/// @file Interpreter_tests.cpp
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, WideRuntimeValues) {
    auto wide{runtime::Value::integer64(5000000000LL)};
    CHECK_EQ(wide.toString(), "5000000000");
    CHECK_EQ(wide.asInt64(), 5000000000LL);
    CHECK(wide.truthy());
    CHECK_NEAR(wide.asFloat(), 5000000000., 0.1);
    CHECK(throws([&] { wide.asInt(); }));
    CHECK_EQ(runtime::Value::integer64(1).asInt(), 1);
}

TEST(QilariumExecution, MainRunsOnlyOnce) {
    Session s{};
    CHECK_EQ(s.run(R"(int main(){print("hello",42);return 3;})").asInt(), 3);
    s.run("1;");
    CHECK_EQ(s.output.str(), "hello 42\n");
}

TEST(QilariumExecution, DiagnosticsRetainSourceLine) {
    Session s{};
    CHECK(s.fails("int x=1;\n\nbad;", "test.qlm:3:"));
    CHECK(s.fails("int z = ;", "No rule matched domain 'language.expr'"));
    CHECK(s.fails("1+=2;", "Expected mutable lvalue"));
}

TEST(QilariumExecution, LocalDiagnosticsPointInsideDeferredFunction) {
    Session s{};
    CHECK(s.fails("void f(){\n int x=4;\n bad;\n}\nf();", "test.qlm:3:"));
}

TEST(LanguageStructure, SkippedBodyIsNotTokenized) {
    Session s{};
    CHECK_EQ(s.run("if(false){ @@@; } else { return 42; }").asInt(), 42);
    CHECK(s.fails("if(true){ @@@; }", "Unexpected character"));
}

TEST(LanguageStructure, DeferredInstallInsideFunction) {
    Session s{};
    CHECK_EQ(
        s.run(R"(
        void install() { language.grammar.add("repeat"); }
        int count = 0;
        void test() {
            install();
            repeat 5 times { count++; }
        }
        test();
        count;
    )")
            .asInt(),
        5);
    CHECK_EQ(s.vm->version(), 1u);
    auto &tree{s.vm->tree()};
    CHECK(tree.size() >= 10u);
    CHECK_EQ(tree.get(3).entryVersion, 0u);
    CHECK_EQ(tree.get(3).exitVersion, 1u);
    CHECK(tree.get(4).parent == 3u);
}

TEST(LanguageStructure, ConditionalInstallationRequiresExecutedPath) {
    Session s{};
    CHECK(s.fails(R"(if(false){ language.grammar.add("repeat"); } repeat 1 times {;} )", "Expected semicolon"));
    CHECK_EQ(s.vm->version(), 0u);
    CHECK_EQ(s.run(R"(int a=0; if(true){language.grammar.add("repeat");} repeat 3 times {a++;} a;)").asInt(), 3);
    CHECK_EQ(s.vm->program().typeOf("a").introducedIn, 0u);
}
