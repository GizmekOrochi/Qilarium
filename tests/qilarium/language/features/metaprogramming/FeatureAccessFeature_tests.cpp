/// @file FeatureAccessFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumReflection, FeaturePropertiesAreVersioned) {
    Session s{};
    auto propertyList{s.run(R"(language.types.get("int").get();)").toString()};
    CHECK(propertyList.find("size") != std::string::npos);
    CHECK_EQ(s.run(R"(language.types.get("int").set("size",8); language.types.int.bits;)").asInt(), 64);
    CHECK_EQ(s.run(R"(V0::type::int.size;)").asInt(), 4);
    CHECK_EQ(s.run("language.version;").asInt(), 1);
    CHECK(s.fails("language.types.int.size=0;", "Invalid type width"));
    CHECK(s.fails(R"(language.types.int.set("name","oops");)", "Read-only property 'name'"));
    CHECK_EQ(s.vm->version(), 1u);
    CHECK_EQ(s.run("sizeof(int);").asInt(), 8);
}

TEST(FeatureAccessFeature, QualifiedSize) {
    programs::integer(R"(language.types.get("int").get("size");)", 4);
}

TEST(FeatureAccessFeature, FullList) {
    programs::integer(R"(len(language.features.get());)", 56);
}

TEST(FeatureAccessFeature, VersionedName) {
    programs::text(R"(language.types.int.name;)", "int");
}

TEST(FeatureAccessFeature, MutateWidth) {
    programs::integer(R"(language.types.int.size=3;language.types.int.bits;)", 24);
}

TEST(FeatureAccessFeature, ZeroWidthRejected) {
    programs::rejects(R"(language.types.int.size=0;)", "Invalid type width");
}

TEST(FeatureAccessFeature, ReflectionFollowsTheTypeRegistry) {
    Session s{};
    CHECK_EQ(s.run("language.types.double.name;").toString(), "float");
    CHECK_EQ(s.run(R"(language.type("double").size;)").asInt(), 8);
    CHECK_EQ(s.run("language.types.function.name;").toString(), "functionType");
    CHECK(s.fails("language.types.arithmetic.name;", "Unknown type"));
    CHECK(s.fails(R"(language.type("arithmetic");)", "Unknown type"));
    CHECK_EQ(s.run("language.features.arithmetic.name;").toString(), "arithmetic");
}
