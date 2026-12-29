/// @file ForFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumExecution, ForContinueBreakAndStep) {
    Session s{};
    CHECK_EQ(s.run("int x=0;for(int i=0;i<8;i++){if(i==2)continue;if(i>4)break;x+=i;}x;").asInt(), 8);
    CHECK(s.fails("i;", "Unknown name i"));
    CHECK_EQ(s.run("for(;;){x++;break;} x;").asInt(), 9);
}

TEST(QilariumReflection, LoopIterationsAreSiblingVersions) {
    Session s{};
    CHECK_EQ(s.run(R"(int total=0;for(int i=0;i<5;i++){language.types.int.size+=1;total++;}total;)").asInt(), 5);
    CHECK_EQ(s.vm->version(), 0u);
    LanguageReflection r{s.language.history()};
    for (VersionId i{1}; i <= 5; ++i) {
        CHECK_EQ(s.language.history().get(i).parents.front(), 0u);
        CHECK_EQ(std::any_cast<std::size_t>(r.get(i, "int", "size")), 5u);
    }
}

TEST(ForFeature, OmitCondition) {
    programs::integer(R"(int i=0;for(;;){if(++i==3)break;}i;)", 3);
}

TEST(ForFeature, OmitStep) {
    programs::integer(R"(int n=0;for(;n<4;){n++;}n;)", 4);
}

TEST(ForFeature, NestedCounterIsolation) {
    programs::integer(R"(int s=0;for(int i=0;i<3;i++){for(int i=0;i<3;i++){s++;}}s;)", 9);
}

TEST(ForFeature, ZeroTrip) {
    programs::integer(R"(int n=0;for(;false;n++){n++;}n;)", 0);
}

TEST(ForFeature, BadHeader) {
    programs::rejects(R"(for(;;;) {break;})", "for header");
}
