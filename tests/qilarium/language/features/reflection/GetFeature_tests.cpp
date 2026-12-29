/// @file GetFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumReflection, CopyingPropertyDoesNotRetainWriteAccess) {
    Session s{};
    CHECK_EQ(s.run("int width=language.types.int.size;width++;width;").asInt(), 5);
    CHECK_EQ(s.vm->version(), 0u);
    CHECK_EQ(s.run("language.types.int.size;").asInt(), 4);
}

TEST(GetFeature, GetScalar) {
    programs::integer(R"(int a=7; get(a,"value");)", 7);
}

TEST(GetFeature, NamedLookup) {
    programs::integer(R"(int n=5;reflect.get("n");)", 5);
}

TEST(GetFeature, PropertyListSize) {
    programs::integer(R"(bool b=true; len(reflect(b).get());)", 4);
}

TEST(GetFeature, ListMembers) {
    programs::text(R"(struct P{int x;int y;};P p; p.get()[1];)", "y");
}

TEST(GetFeature, MisspelledProperty) {
    programs::rejects(R"(int n; get(n,"missing");)", "Unknown property");
}
