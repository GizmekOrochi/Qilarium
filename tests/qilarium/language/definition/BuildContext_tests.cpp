/// @file BuildContext_tests.cpp
#include "support/Language.hpp"
using namespace language_tests;

TEST(LanguageDefinition, InstallersRunOnceInOrder) {
    std::vector<std::string> trace;
    auto d = std::make_shared<controllers::EngineFeature>("first");
    d->onInstall([&](controllers::EngineController&) { trace.push_back("engine"); });
    auto install = [&](BuildContext& c, const controllers::EngineFeature& descriptor) {
        CHECK(c.engine().hasFeature(descriptor.name()));
        trace.push_back(descriptor.name());
    };
    Feature second = feature("second", {"first"});
    second.install = install;
    Language lang(LanguageBuilder().add(second).add({d, {}, install}).build());
    auto rules = lang.history().prepare(0);
    CHECK(rules == lang.history().prepare(0));
    CHECK(trace == std::vector<std::string>({"engine", "first", "second"}));
}

TEST(LanguageDefinition, NativeEssentialsReceivesEvaluatedArguments) {
    auto features = standardLanguage().features();
    auto native = feature("native", {"call"});
    native.install = [](BuildContext& c, const controllers::EngineFeature&) {
        c.essentials().functionRegistry().native("twice", [](const ast::NodeList& args, runtime::RuntimeContext& ctx) {
            return runtime::Value::integer(2 * ctx.eval(*args.at(0)).asInt());
        });
    };
    features.emplace("native", native);
    Language language{LanguageDefinition{std::move(features)}};
    CHECK_EQ(language.interpreter()->run(sourceOf("twice(20+1);")).asInt(), 42);
}

TEST(QilariumExecution, LiteralBindingsUseTheAssetRegistry) {
    Session s;
    const auto& c = s.language.history().prepare(0)->rules();
    auto tree = c.engine().parse("12",c.atomic().expressionDomain());
    auto type = c.types().resolveLiteral(*tree);
    CHECK(type && type->name == "int");
}
