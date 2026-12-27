/// @file Language_tests.cpp
#include "support/Language.hpp"
using namespace language_tests;

TEST(LanguageHistory, ForkedFacadeHasIndependentHead) {
    Language language(standardLanguage());
    auto branch = language.fork();
    auto id = LanguageReflection(language.history()).set(0, "int", "size", 8);
    branch.activate(id);
    CHECK_EQ(language.head(), 0u);
    CHECK_EQ(branch.interpreter()->run(sourceOf("sizeof(int);")).asInt(), 8);
    CHECK_EQ(language.interpreter()->run(sourceOf("sizeof(int);")).asInt(), 4);
}

TEST(LanguageHistory, InterpreterOwnsHistoryAndIsolatesPrograms) {
    auto vm = Language(standardLanguage()).interpreter();
    vm->run(sourceOf("int answer=42;"));
    CHECK_EQ(vm->run(sourceOf("answer;")).asInt(), 42);
    Language language(standardLanguage());
    auto a = language.interpreter();
    auto b = language.interpreter();
    a->run(sourceOf("int x=4; language.types.int.size=8;"));
    CHECK_EQ(b->version(), 0u);
    CHECK(throws([&] { b->run(sourceOf("x;")); }, "Unknown name"));
    CHECK_EQ(a->program().get("x").asInt(), 4);
}
