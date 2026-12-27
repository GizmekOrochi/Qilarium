/// @file DoWhileFeature_tests.cpp
#include "support/Programs.hpp"

TEST(DoWhileFeature, AlwaysRunsOnce) {
    programs::integer(R"(int n=0;do {++n;}while(false); n;)", 1);
}

TEST(DoWhileFeature, SingleBody) {
    programs::integer(R"(int n=0;do n++;while(n<3); n;)", 3);
}

TEST(DoWhileFeature, ContinueChecksCondition) {
    programs::integer(R"(int i=0;do {if(++i<3)continue;break;}while(i<6); i;)", 3);
}

TEST(DoWhileFeature, MissingTail) {
    programs::rejects(R"(do{1;};)", "Expected while");
}
