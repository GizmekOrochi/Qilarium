/// @file BreakFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumReflection, LoopBreakAndReturnRestoreEntryVersion) {
    Session s{};
    s.run("while(true){language.types.int.size=8;break;}");
    CHECK_EQ(s.vm->version(), 0u);
    CHECK_EQ(s.run("int f(){for(;;){int n=3;language.types.int.size=8;return n;}} f();").asInt(), 3);
    CHECK_EQ(s.vm->version(), 0u);
}

TEST(BreakFeature, OnlyInnerLoopExits) {
    programs::integer(R"(int x=0;for(int i=0;i<4;i++){while(true){++x;break;}}x;)", 4);
}

TEST(BreakFeature, SkipForStep) {
    programs::integer(R"(int i=0;for(;true;i++)break;i;)", 0);
}

TEST(BreakFeature, NearestSwitchConsumes) {
    programs::integer(R"(int n=0;for(int i=0;i<2;i++){switch(i){default:break;}n++;} n;)", 2);
}

TEST(BreakFeature, OutsideLoop) {
    programs::rejects(R"(break;)", "break outside");
}
