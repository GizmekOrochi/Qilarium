/// @file StandardLanguage_tests.cpp
#include "support/Language.hpp"
using namespace language_tests;

TEST(LanguageDefinition, StandardFeatureSet) {
    auto root = standardLanguage();
    CHECK_EQ(root.features().size(), 56u);
    auto rules = LanguageBuilder::materialize(7, root);
    CHECK_EQ(rules->version(), 7u);
    CHECK(rules->rules().types().finalized());
    CHECK_EQ(rules->rules().types().requirePrimitive("int").bits, 32u);
    CHECK(rules->rules().atomic().hasCapability("expression.atom"));
    CHECK(rules->rules().essentials().hasFeature("essentials.program"));
    for (auto& [id, feature] : root.features()) {
        CHECK(id == feature.definition->name());
        CHECK(rules->rules().engine().hasFeature(id));
    }
}
