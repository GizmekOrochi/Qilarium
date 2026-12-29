/// @file ReflectFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumReflection, ReadAndWriteProgramWithoutNewVersion) {
    Session s{};
    CHECK_EQ(s.run(R"(int x=4; reflect(x).set("value",7); reflect(x).value+=3; get(x,"value");)").asInt(), 10);
    CHECK_EQ(s.run(R"(reflect(x).get("type");)").toString(), "int");
    CHECK_EQ(s.run("reflect(x).revision;").toString(), "V0::int");
    CHECK_EQ(s.run("len(reflect(x).get());").asInt(), 4);
    CHECK_EQ(s.vm->version(), 0u);
    CHECK(s.fails(R"(reflect(x).set("type", "float");)", "Read-only program property"));
}

TEST(ReflectFeature, ObserveName) {
    programs::text(R"(int x; reflect(x).type;)", "int");
}

TEST(ReflectFeature, ObserveRevision) {
    programs::text(R"(int x;language.types.int.bits=48;reflect(x).revision;)", "V0::int");
}

TEST(ReflectFeature, ObserveConstness) {
    programs::boolean(R"(const int x=1; reflect(x).constant;)", true);
}

TEST(ReflectFeature, TemporaryRejected) {
    programs::rejects(R"(reflect(1+2);)", "requires a binding");
}
