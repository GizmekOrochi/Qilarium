/// @file PropertyAccessFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumReflection, ReflectedFieldsAndMetadata) {
    Session s{};
    s.run("struct P {int x;int y;}; P p={1,2};");
    auto version{s.vm->version()};
    CHECK_EQ(s.run(R"(set(p,"x",7); get(p,"x")+p.y;)").asInt(), 9);
    CHECK_EQ(s.run("p.get()[0];").toString(), "x");
    CHECK_EQ(s.vm->version(), version);
    CHECK(s.fails(R"(p.set("unknown",3);)", "Unknown property unknown"));
}

TEST(PropertyAccessFeature, ChainedProperties) {
    programs::integer(R"(language.types.int.size=8;language.types.int.size;)", 8);
}

TEST(PropertyAccessFeature, PropertyAlias) {
    programs::integer(R"(Feature f=language.types.int; f.bits;)", 32);
}

TEST(PropertyAccessFeature, WriteThroughReflectedValue) {
    programs::integer(R"(int x=1; reflect(x).value+=4;x;)", 5);
}

TEST(PropertyAccessFeature, ReadTypeOfField) {
    programs::text(R"(struct X{int n;};X x; reflect(x.n).type;)", "int");
}
