/// @file ConditionalFeature_tests.cpp
#include "support/Programs.hpp"

TEST(ConditionalFeature, OnlySelectedArmRuns) {
    programs::integer(R"(false ? 1/0 : 8;)", 8);
}

TEST(ConditionalFeature, NestedRightBinding) {
    programs::integer(R"(false ? 1 : false ? 2 : 9;)", 9);
}

TEST(ConditionalFeature, SelectedMutation) {
    programs::integer(R"(int i=0;true ? ++i : --i;i;)", 1);
}

TEST(ConditionalFeature, ConditionalAssignment) {
    programs::integer(R"(int n=0;n=1<2?5:3;n;)", 5);
}
