/// @file PrimitiveFeature_tests.cpp
#include "support/Programs.hpp"
#include <qilarium/language/Features.hpp>
#include <qilarium/language/definition/LanguageBuilder.hpp>

TEST(PrimitiveFeature, ScriptPrimitiveUsesExactWidth) {
    programs::integer(R"(language.types.primitive("u24",24,8,"unsigned"); u24 x=255; sizeof(x);)", 3);
}
TEST(PrimitiveFeature, ScriptPrimitiveChecksOverflow) {
    programs::rejects(R"(language.types.primitive("u5",5,1,"unsigned"); u5 x=32;)", "overflow");
}
TEST(PrimitiveFeature, HostFactoryUsesSameDescriptor) {
    using namespace qilarium::language;
    auto builder{LanguageBuilder{}};
    builder.add(features::primitiveFeature("u24", 24, 8, "unsigned"));
    auto prepared{LanguageBuilder::materialize(0, builder.build())};
    const auto &type{prepared->rules().types().requirePrimitive("u24")};
    CHECK_EQ(type.bits, 24U);
    CHECK(type.extensions.get<features::ScalarSemantics>()->format == features::ScalarFormat::Unsigned);
}
