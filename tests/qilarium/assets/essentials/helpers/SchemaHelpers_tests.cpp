#include "tester.hpp"

#include "qilarium/assets/essentials/helpers/SchemaHelpers.hpp"
#include "qilarium/engine/syntax/Node.hpp"

namespace {

using qilarium::ast::FieldKind;

TEST(SchemaHelpers, MaybeTraitsDisabledReturnsEmpty) {
    const auto traits{qilarium::assets::essentials::helpers::maybeTraits(false, {"expression", "statement"})};

    CHECK(traits.empty());
}

TEST(SchemaHelpers, MaybeTraitsEnabledReturnsTraits) {
    const auto traits{qilarium::assets::essentials::helpers::maybeTraits(true, {"expression", "statement"})};

    CHECK(traits.size() == 2);
    CHECK(traits[0] == "expression");
    CHECK(traits[1] == "statement");
}

TEST(SchemaHelpers, NodeFieldBuildsSchema) {
    const auto field{
        qilarium::assets::essentials::helpers::nodeField("value", false, {"IntegerLiteral"}, {"expression"})};

    CHECK(field.name == "value");
    CHECK(field.kind == FieldKind::Node);
    CHECK(!field.required);
    CHECK(field.allowedNodeKinds.size() == 1);
    CHECK(field.allowedNodeKinds[0] == "IntegerLiteral");
    CHECK(field.allowedNodeTraits.size() == 1);
    CHECK(field.allowedNodeTraits[0] == "expression");
}

TEST(SchemaHelpers, NodeListFieldBuildsSchema) {
    const auto field{qilarium::assets::essentials::helpers::nodeListField("items", true, {"Statement"}, {"statement"})};

    CHECK(field.name == "items");
    CHECK(field.kind == FieldKind::NodeListField);
    CHECK(field.required);
    CHECK(field.allowedNodeKinds.size() == 1);
    CHECK(field.allowedNodeKinds[0] == "Statement");
    CHECK(field.allowedNodeTraits.size() == 1);
    CHECK(field.allowedNodeTraits[0] == "statement");
}

TEST(SchemaHelpers, StringFieldBuildsSchema) {
    const auto field{qilarium::assets::essentials::helpers::stringField("name", true)};

    CHECK(field.name == "name");
    CHECK(field.kind == FieldKind::String);
    CHECK(field.required);
    CHECK(field.allowedNodeKinds.empty());
    CHECK(field.allowedNodeTraits.empty());
}

} // namespace
