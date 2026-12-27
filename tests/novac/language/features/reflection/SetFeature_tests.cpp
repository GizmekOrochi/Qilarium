/// @file SetFeature_tests.cpp
#include "support/Programs.hpp"

TEST(SetFeature, ProgramWriteDoesNotFork) {
    programs::integer(R"(int n; set(n,"value",7); language.version;)", 0);
}

TEST(SetFeature, WriteThroughHandle) {
    programs::integer(R"(int n;reflect(n).set("value",8);n;)", 8);
}

TEST(SetFeature, MemberWrite) {
    programs::integer(R"(struct X{int a;};X x; x.set("a",4); x.a;)", 4);
}

TEST(SetFeature, CannotChangeTypeTag) {
    programs::rejects(R"(int n;set(n,"revision","V4");)", "Read-only");
}

TEST(SetFeature, RejectConst) {
    programs::rejects(R"(const int n=4;set(n,"value",3);)", "constant");
}
