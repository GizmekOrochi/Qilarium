/// @file ImportFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumModules, CanonicalIdAndMissingModule) {
    Session s{};
    s.vm->addModule({"math", "math.qlm", "int x=42;export x;"});
    CHECK(s.fails(R"(import "unknown";)", "unable to resolve source 'unknown'"));
    CHECK_EQ(s.run(R"(import "math";x;)").asInt(), 42);
    CHECK(throws([&] { s.vm->addModule({"math", "math.qlm", ""}); }));
    CHECK(s.fails("export int y=1;", "export outside module"));
}

TEST(QilariumModules, CyclesLeaveProgramUsable) {
    Session s{};
    s.vm->addModule({"a", "a.qlm", R"(import "b";)"});
    s.vm->addModule({"b", "b.qlm", R"(import "a";)"});
    CHECK(s.fails(R"(import "a";)", "cycle"));
    CHECK(s.fails(R"(import "b";)", "cycle"));
    CHECK_EQ(s.run("6*7;").asInt(), 42);
}

TEST(QilariumModules, RejectNameConflictsWithoutPartialImports) {
    Session s{};
    s.vm->addModule({"dup", "dup.qlm", "export int a=5; export int x=4;"});
    CHECK(s.fails(R"(int x=3; import "dup";)", "conflict"));
    CHECK(s.fails("a;", "Unknown name a"));
    CHECK_EQ(s.run("x;").asInt(), 3);
}

TEST(ImportFeature, UnresolvedName) {
    programs::rejects(R"(import "missing.qlm";)", "missing.qlm");
}

TEST(ImportFeature, WrongSpecifier) {
    programs::rejects(R"(import 42;)", "Expected string");
}
