/// @file SwitchFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, SwitchAndFallthrough) {
    Session s{};
    CHECK_EQ(s.run("int x=0;switch(2){case 1:x=7;break;case 2:x=4;default:x+=2;}x;").asInt(), 6);
    CHECK_EQ(s.run("switch(8){default:x=42;break;case 2:x=88;}x;").asInt(), 42);
    CHECK(s.fails("switch(1){default:;default:;}", "Invalid default label"));
}

TEST(SwitchFeature, EmptySelection) {
    programs::integer(R"(int x=4;switch(3){}x;)", 4);
}

TEST(SwitchFeature, GroupedCases) {
    programs::integer(R"(switch(2){case 1:case 2:return 3;default:return 4;})", 3);
}

TEST(SwitchFeature, DefaultBeforeMatch) {
    programs::integer(R"(switch(2){default:return 1;case 2:return 2;})", 2);
}

TEST(SwitchFeature, MatchOnlyOnce) {
    programs::integer(R"(int n=0;switch(++n){case 1:break;case 2:break;}n;)", 1);
}

TEST(SwitchFeature, InvalidDefault) {
    programs::rejects(R"(switch(1){default:;default:;})", "default");
}
