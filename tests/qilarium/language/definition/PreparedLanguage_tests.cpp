/// @file PreparedLanguage_tests.cpp
#include "support/Language.hpp"

using namespace language_tests;

TEST(LanguageDefinition, NonStandardEngineDomain) {
    auto plugin{feature("plugin")};
    plugin.install = [](BuildContext &c, const controllers::EngineFeature &) {
        c.atomic().integer();
        c.engine().setStartDomain(c.atomic().expressionDomain());
        c.boundaries().add([](const InterpretationUnit &rest, std::size_t) { return rest.end; });
    };
    Language custom{LanguageBuilder().add(plugin).build()};
    CHECK_EQ(custom.interpreter()->run(sourceOf("42")).asInt(), 42);
}
