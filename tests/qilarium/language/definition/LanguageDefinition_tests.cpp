/// @file LanguageDefinition_tests.cpp
#include "support/Language.hpp"

using namespace language_tests;

TEST(LanguageDefinition, SnapshotMutableAlias) {
    auto def{std::make_shared<controllers::EngineFeature>("plugin")};
    def->description("first");
    LanguageBuilder b{};
    b.add({def, {}, {}});
    def->description("second");
    auto d{b.build()};
    CHECK_EQ(d.get("plugin").definition->description(), "first");
}
