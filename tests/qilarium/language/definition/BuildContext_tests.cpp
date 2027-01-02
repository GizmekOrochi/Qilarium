/// @file BuildContext_tests.cpp
#include "support/Language.hpp"

using namespace language_tests;

TEST(LanguageDefinition, InstallersRunOnceInOrder) {
    std::vector<std::string> trace{};
    auto d{std::make_shared<controllers::EngineFeature>("first")};
    d->onInstall([&](controllers::EngineController &) { trace.push_back("engine"); });
    auto install{[&](BuildContext &c, const controllers::EngineFeature &descriptor) {
        CHECK(c.engine().hasFeature(descriptor.name()));
        trace.push_back(descriptor.name());
    }};
    Feature second{feature("second", {"first"})};
    second.install = install;
    Language lang{LanguageBuilder().add(second).add({d, {}, install}).build()};
    auto rules{lang.history().prepare(0)};
    CHECK(rules == lang.history().prepare(0));
    CHECK(trace == std::vector<std::string>({"engine", "first", "second"}));
}

TEST(LanguageDefinition, NativeEssentialsReceivesEvaluatedArguments) {
    auto features{standardLanguage().features()};
    auto native{feature("native", {"call"})};
    native.install = [](BuildContext &c, const controllers::EngineFeature &) {
        c.essentials().functionRegistry().native("twice", [](const ast::NodeList &args, runtime::RuntimeContext &ctx) {
            return runtime::Value::integer(2 * ctx.eval(*args.at(0)).asInt());
        });
    };
    features.emplace("native", native);
    Language language{LanguageDefinition{std::move(features)}};
    CHECK_EQ(language.interpreter()->run(sourceOf("twice(20+1);")).asInt(), 42);
}

TEST(QilariumExecution, LiteralBindingsUseTheAssetRegistry) {
    Session s{};
    const auto &c{s.language.history().prepare(0)->rules()};
    auto tree{c.engine().parse("12", c.atomic().expressionDomain())};
    auto type{c.types().resolveLiteral(*tree)};
    CHECK(type && type->name == "int");
}

TEST(LanguageSemantics, SourceSignatureAndHostSolverAgree) {
    using namespace assets::types;
    Session s{};
    s.run(R"(
        struct A { int n; }; struct B { int n; };
        B asB(A a) { B b={a.n}; return b; }
        int total(B b, int n) { return b.n+n; }
        language.conversions.add("A", "B", asB, "implicit", 7);
        language.operators.add("+", "B", "int", "int", total);
        A a={6};
    )");
    auto snapshot{s.language.history().prepare(s.vm->version())};
    const auto &c{snapshot->rules()};
    const TypeId inputs[]{TypeId{"A"}, TypeId{"int"}};
    auto match{c.types().resolveOperationDetailed(c.operation("+"), inputs)};
    CHECK(match.ok());
    CHECK_EQ(match.resolution->result.name, "int");
    CHECK_EQ(match.resolution->conversions.size(), 1u);
    const auto &step{match.resolution->conversions.front()};
    CHECK_EQ(step.conversion.rank, 7u);
    CHECK_EQ(step.target.name, "B");
    CHECK_EQ(match.resolution->extensions.get<features::Handler>()->name, "total");
    CHECK_EQ(s.run("a+5;").asInt(), 11);
}

TEST(LanguageSemantics, NativeSignatureIsExecutableFromSource) {
    using namespace assets::types;
    Session s{};
    auto plus{feature("customSum", {"arithmetic","call"})};
    plus.install = [](BuildContext &c, const controllers::EngineFeature &) {
        c.essentials().functionRegistry().native("offset", [](const ast::NodeList &args, runtime::RuntimeContext &ctx) {
            return runtime::Value::integer(ctx.eval(*args[0]).asInt() + ctx.eval(*args[1]).asInt() + 10);
        });
        OperationSignature sig{{TypeId{"int"}, TypeId{"int"}}, TypeId{"int"}};
        sig.extensions.set(features::Handler{"offset"});
        c.types().registerOperation(c.operation("+"), std::move(sig));
    };
    s.vm->activate(s.language.history().fork(0, {{"customSum", plus}}));
    CHECK_EQ(s.run("20+12;").asInt(), 42);
    CHECK_EQ(s.run("V0::operators::add(20,12);").asInt(), 32);
}

TEST(LanguageSemantics, ExplicitConversionsDoNotCompeteForOverloads) {
    Session s{};
    s.run(R"(
        struct A { int v; }; struct B { int v; };
        B toB(A a) { B b={a.v}; return b; }
        int addB(B b, int i) { return b.v+i; }
        language.conversions.add("A", "B", toB, "explicit");
        language.operators.add("+", "B", "int", "int", addB);
        A a={2};
    )");
    CHECK(s.fails("a+1;", "No operator"));
    CHECK(s.fails("B b=a;", "Explicit cast required"));
    CHECK_EQ(s.run("B(a)+1;").asInt(), 3);
}

TEST(LanguageSemantics, EqualCostsAreAmbiguousWithoutCallingHandlers) {
    Session s{};
    s.run(R"(
        struct A { int n; }; struct B { int n; }; struct C { int n; };
        int calls=0;
        B toB(A a) { calls++; B b={1}; return b; }
        C toC(A a) { calls++; C c={1}; return c; }
        int total(auto arg, int i) { return arg.n+i; }
        language.conversions.add("A","B",toB);
        language.conversions.add("A","C",toC);
        language.operators.add("+","B","int","int",total);
        language.operators.addGeneric("+","C","int","int",total);
        A a;
    )");
    CHECK(s.fails("a+1;", "ambiguous overload"));
    CHECK_EQ(s.run("calls;").asInt(), 0);
}

TEST(LanguageSemantics, SharedScalarPolicyTracksLiteralRoles) {
    using namespace assets::types;
    Session s{};
    s.run(R"(
        language.types.primitive("s12", 12, 1, "signed");
        language.types.role("integer", "s12");
        auto n = 21+21;
    )");
    auto snapshot{s.language.history().prepare(s.vm->version())};
    const auto &c{snapshot->rules()};
    auto tree{c.engine().parse("12", c.atomic().expressionDomain())};
    const auto literal{c.types().resolveLiteral(*tree)};
    CHECK(literal.has_value());
    CHECK_EQ(literal->name, "s12");
    CHECK_EQ(s.vm->program().typeOf("n").name, "s12");
    CHECK(c.types().canImplicitlyConvert(TypeId{"s12"}, TypeId{"float"}));
    const TypeId inputs[]{TypeId{"s12"}, TypeId{"float"}};
    auto promoted{c.types().resolveOperationDetailed(c.operation("+"), inputs)};
    CHECK(promoted.ok());
    CHECK_EQ(promoted.resolution->result.name, "float");
    auto before{s.vm->version()};
    CHECK(s.fails(R"(language.types.role("truth","s12");)", "Incompatible scalar role"));
    CHECK_EQ(s.vm->version(), before);
}

TEST(LanguageSemantics, TypedNativeReturnKeepsTheDeclaredScalar) {
    Session s{};
    auto native{feature("native", {"call"})};
    native.install = [](BuildContext &c, const controllers::EngineFeature &) {
        c.essentials().functionRegistry().native("sum", [](const ast::NodeList &args, runtime::RuntimeContext &ctx) {
            return runtime::Value::integer(ctx.eval(*args[0]).asInt() + ctx.eval(*args[1]).asInt());
        });
    };
    s.vm->activate(s.language.history().fork(0, {{"native", native}}));
    s.run(R"(
        language.types.primitive("Tiny", 4, 1, "unsigned");
        language.operators.add("+", "Tiny", "Tiny", "Tiny", "sum");
        Tiny a=6, b=4; auto c=a+b;
    )");
    CHECK_EQ(s.vm->program().typeOf("c").name, "Tiny");
    CHECK_EQ(s.vm->program().getBits("c").toUnsigned(), 10u);
    CHECK(s.fails("c+a;", "Integer overflow"));
}

TEST(LanguageSemantics, PinnedOverloadShadowsOnlyOneSpecialization) {
    Session s{};
    s.run(R"(
        language.types.primitive("Tiny", 4, 1, "unsigned");
        int exact(auto a, auto b) { return 1; }
        int current(auto a, auto b) { return 2; }
        language.operators.addGeneric("+", "Tiny", "Tiny", "int", current);
        language.operators.add("+", "Tiny", "Tiny", "int", exact);
        Tiny old=3;
    )");
    CHECK_EQ(s.run("old+old;").asInt(), 1);
    auto before{s.vm->version()};
    CHECK_EQ(s.run("language.types.Tiny.bits=5; Tiny recent=4; recent+recent;").asInt(), 2);
    CHECK_EQ(s.run("old+old;").asInt(), 1);
    CHECK(s.fails("recent+old;", "No operator"));
    s.vm->activate(before);
    CHECK_EQ(s.run("old+old;").asInt(), 1);
}

TEST(LanguageSemantics, InvalidDefinitionIsNotPublished) {
    Session s{};
    s.run("int wrong(int arg){return arg;} struct A{int a;}; struct B{int b;};");
    auto before{s.vm->version()};
    auto size{s.language.history().size()};
    CHECK(s.fails(R"(language.operators.add("+","int","int",wrong);)", "arity"));
    CHECK(s.fails(R"(language.conversions.add("A","B");)", "requires a handler"));
    CHECK(s.fails(R"(language.types.primitive("auto",8,8,"signed");)", "duplicate type"));
    CHECK(s.fails(R"(language.types.primitive("list",8,8,"signed");)", "duplicate type"));
    CHECK(s.fails(R"(language.types.primitive("V19",8,8,"signed");)", "duplicate type"));
    CHECK(s.fails(R"(language.types.primitive("u5",5,1,"unsigned",0,"big");)", "whole-byte"));
    CHECK_EQ(s.vm->version(), before);
    CHECK_EQ(s.language.history().size(), size);
}

TEST(LanguageSemantics, EnumIsNominalInTheSdkAndInSource) {
    Session s{};
    s.run("enum Color { Red=3, Blue }; Color c=Blue;");
    auto snapshot{s.language.history().prepare(s.vm->version())};
    const auto &registry{snapshot->rules().types()};
    CHECK(registry.hasPrimitive("Color"));
    CHECK(!registry.equivalent(assets::types::TypeId{"Color"}, assets::types::TypeId{"int"}));
    CHECK_EQ(s.vm->program().typeOf("c").name, "Color");
}

TEST(LanguageSemantics, CodecLengthAndBitAlphabetAreCheckedBeforeMutation) {
    Session s{};
    s.run(R"(
        string encode(int x) { return x==0 ? "00" : "1"; }
        int decode(string bits) { return 0; }
        language.types.codec("Code", 2, 1, "int", encode, decode);
        Code code=0;
    )");
    CHECK(s.fails("code=1;", "width"));
    CHECK(s.fails(R"(code=language.types.Code.fromBits("1X");)", "binary"));
    CHECK_EQ(s.vm->program().getBits("code").toUnsigned(), 0u);
}

TEST(LanguageSemantics, AtomicAndSourceLiteralsKeepTheSameSuffix) {
    Session s{};
    s.run(R"(
        language.types.primitive("u5",5,1,"unsigned");
        language.types.literal("_u5","u5","int");
        auto x=17_u5;
    )");
    auto snapshot{s.language.history().prepare(s.vm->version())};
    const auto &c{snapshot->rules()};
    auto ast{c.engine().parse("17_u5", c.atomic().expressionDomain())};
    auto type{c.types().resolveLiteral(*ast)};
    CHECK(type && type->name == "u5");
    CHECK_EQ(type->name, s.vm->program().typeOf("x").name);
    CHECK(s.fails("17_bad;", "Unexpected literal suffix"));
    auto invalid{c.engine().parse("17_bad", c.atomic().expressionDomain())};
    CHECK(throws([&] { c.types().resolveLiteral(*invalid); }, "Unexpected literal suffix"));
}
