/// @file ProgramState_tests.cpp
#include "support/Language.hpp"
using namespace language_tests;

TEST(LanguageHistory, ExplicitScopeAndHostAccess) {
    Session s;
    s.run("int x=5; const int k=2;");
    auto& program = s.vm->program();
    program.set("x", runtime::Value::integer(6));
    program.pushScope();
    s.run("int x=3;");
    CHECK_EQ(program.get("x").asInt(), 3);
    program.popScope();
    CHECK_EQ(program.get("x").asInt(), 6);
    CHECK_EQ(program.typeOf("x").introducedIn, 0u);
    CHECK(throws([&] { program.popScope(); }));
    CHECK(throws([&] { program.retain(nullptr); }));
    CHECK(throws([&] { program.set("k", runtime::Value::integer(7)); }));
    CHECK(throws([&] { program.set("x", runtime::Value::string("bad")); }));
}

TEST(LanguageHistory, MemoryIsPerProgramAndPerRevision) {
    using namespace qilarium::assets::memory;
    Session s;
    auto& history = s.language.history();
    auto base = history.prepare(0);
    auto& old = s.vm->program().memory(base);
    auto space = old.createAddressSpace("ram", 64, std::make_unique<BitStorageAccess>(64));
    auto all = old.createRegion("heap", AddressRange{Address{space, 0}, 64});
    auto a = old.allocate(all, assets::types::TypeId{"int"});
    auto b = old.allocate(all, assets::types::TypeId{"int"});
    CHECK_EQ(a.address.bitOffset, 0u);
    CHECK_EQ(b.address.bitOffset, 32u);
    auto other = s.language.interpreter();
    CHECK(!other->program().memory(base).hasAddressSpace(space));
    auto child = LanguageReflection(history).set(0, "int", "size", 8);
    CHECK(!s.vm->program().memory(history.prepare(child)).hasAddressSpace(space));
    CHECK(s.vm->program().memory(base).hasAddressSpace(space));
}

TEST(LanguageHistory, HostWritesObserveIntegerWidths) {
    Session s;
    s.run("language.types.int.bits=8;int small;language.types.int.size=8;int big=0;");
    auto& program = s.vm->program();
    CHECK(throws([&] {program.set("small",runtime::Value::integer(128));}));
    program.set("big", runtime::Value::integer64(5000000000LL));
    CHECK_EQ(program.get("big").asInt64(), 5000000000LL);
}
