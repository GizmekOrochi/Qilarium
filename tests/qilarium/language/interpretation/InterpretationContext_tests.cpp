/// @file InterpretationContext_tests.cpp
#include "support/Language.hpp"
using namespace language_tests;

TEST(LanguageHistory, ContextPinsRegistryUntilNextUnit) {
    auto h = std::make_shared<VersionHistory>(standardLanguage());
    auto rules = h->prepare(0);
    runtime::RuntimeContext runtime(rules->rules().engine().runtime());
    ProgramState program;
    program.retain(rules);
    InterpretationContext ctx(h, program, rules, runtime);
    Interpreter interpreter(h);
    auto src = std::make_shared<const source::Source>(sourceOf("language.types.int.size=8;"));
    interpreter.execute({src, 0, src->text.size()}, ctx);
    CHECK_EQ(ctx.version(), 1u);
    CHECK_EQ(ctx.pinned().version(), 0u);
    CHECK(&ctx.runtime() == &runtime);
    CHECK(&ctx.program() == &program);
    CHECK(throws([&] { ctx.activate(99); }));
    CHECK(throws([&] { InterpretationContext wrong(h, program, h->prepare(1), runtime); }));
    CHECK(throws([&] { interpreter.execute({src, 0, src->text.size()}, ctx); }));
}
