/// @file ProgramState_tests.cpp
#include "support/Language.hpp"

using namespace language_tests;

TEST(LanguageHistory, ExplicitScopeAndHostAccess) {
    Session s{};
    s.run("int x=5; const int k=2;");
    auto &program{s.vm->program()};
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
    Session s{};
    auto &history{s.language.history()};
    auto base{history.prepare(0)};
    auto &old{s.vm->program().memory(base)};
    auto space{old.createAddressSpace("ram", 64, std::make_unique<BitStorageAccess>(64))};
    auto all{old.createRegion("heap", AddressRange{Address{space, 0}, 64})};
    auto a{old.allocate(all, assets::types::TypeId{"int"})};
    auto b{old.allocate(all, assets::types::TypeId{"int"})};
    CHECK_EQ(a.address.bitOffset, 0u);
    CHECK_EQ(b.address.bitOffset, 32u);
    auto other{s.language.interpreter()};
    CHECK(!other->program().memory(base).hasAddressSpace(space));
    auto child{LanguageReflection(history).set(0, "int", "size", 8)};
    CHECK(!s.vm->program().memory(history.prepare(child)).hasAddressSpace(space));
    CHECK(s.vm->program().memory(base).hasAddressSpace(space));
}

TEST(LanguageHistory, HostWritesObserveIntegerWidths) {
    Session s{};
    s.run("language.types.int.bits=8;int small;language.types.int.size=8;int big=0;");
    auto &program{s.vm->program()};
    CHECK(throws([&] { program.set("small", runtime::Value::integer(128)); }));
    program.set("big", runtime::Value::integer64(5000000000LL));
    CHECK_EQ(program.get("big").asInt64(), 5000000000LL);
}

TEST(ProgramBits, HostReplacementPreservesMemberAddressesAndPadding) {
    using assets::types::BitValue;
    Session s{};
    s.run(R"(
        language.types.primitive("u3", 3, 1, "unsigned");
        language.types.layout("Record", 8, 8, "a", "u3", 0, "b", "u3", 5);
        Record record = {2, 4};
        u3 *address = &record.b;
    )");
    auto &program{s.vm->program()};
    CHECK_EQ(program.getBits("record").toUnsigned(), 130u);
    program.setBits("record", BitValue::fromUnsigned(0x5F, 8));
    CHECK_EQ(s.run("*address;").asInt(), 2);
    s.run("*address=3;");
    CHECK_EQ(program.getBits("record").toUnsigned(), 0x7Fu);
    CHECK(throws([&] { program.setBits("record", BitValue{7}); }, "width"));
    CHECK_EQ(program.getBits("record").toUnsigned(), 0x7Fu);
}

TEST(ProgramBits, InvalidHostWritesLeaveValuesIntact) {
    using assets::types::BitValue;
    Session s{};
    s.run("bool b=true; const int n=2; string t;");
    auto &program{s.vm->program()};
    CHECK(throws([&] { program.setBits("b", BitValue::fromUnsigned(3, 8)); }, "boolean"));
    CHECK(throws([&] { program.setBits("n", BitValue{32}); }, "constant"));
    CHECK(throws([&] { program.getBits("t"); }, "no bit storage"));
    CHECK(program.get("b").asBool());
    CHECK_EQ(program.getBits("n").toUnsigned(), 2u);
}

namespace {
using namespace qilarium::assets::types;

class InvertedNibble final : public StorageCapability {
public:
    BitValue load(const StorageContext &context, const TypeDefinition &, const BitStorage &storage,
                  BitAddress where) const override {
        return BitValue::fromUnsigned(15 ^ context.loadBits(storage, where, 4).toUnsigned(), 4);
    }

    void store(const StorageContext &context, const TypeDefinition &, BitStorage &storage, BitAddress where,
               const BitValue &value) const override {
        context.storeBits(storage, where, BitValue::fromUnsigned(15 ^ value.toUnsigned(), 4));
    }
};
} // namespace

TEST(ProgramBits, NativeStorageIsAppliedToExecutionAndPackedFields) {
    Session s{};
    auto custom{feature("Nibble")};
    custom.install = [](BuildContext &c, const controllers::EngineFeature &) {
        c.types().definePrimitive("Nibble").bits(4).alignmentBits(1).unsignedType()
            .representation<IntegerRepresentation>(IntegerEncoding::PureBinary)
            .capability<StorageCapability, InvertedNibble>().commit();
    };
    s.vm->activate(s.language.history().fork(0, {{"Nibble", custom}}));
    s.run(R"(
        language.types.packed("Pair", "Nibble", "x", "y");
        Nibble n=3; Pair p={n,4}; p.y+=1;
    )");
    auto &program{s.vm->program()};
    CHECK_EQ(program.getBits("n").toUnsigned(), 12u);
    CHECK_EQ(program.getBits("p").toUnsigned(), 0xACu);
    CHECK_EQ(s.run("p.x+p.y;").asInt(), 8);
    program.setBits("n", BitValue::fromUnsigned(14, 4));
    CHECK_EQ(program.get("n").asInt(), 1);
    program.set("n", runtime::Value::integer(7));
    CHECK_EQ(program.getBits("n").toUnsigned(), 8u);
}
