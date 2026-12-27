/// @file ContinueFeature_tests.cpp
#include "support/Programs.hpp"

TEST(ContinueFeature, OnlyOddValues) {
    programs::integer(R"(int s=0;for(int i=1;i<=5;i++){if(i%2==0)continue;s+=i;}s;)", 9);
}

TEST(ContinueFeature, SwitchInsideLoop) {
    programs::integer(R"(int n=0;for(int i=0;i<3;i++){switch(i){case 1:continue;}++n;}n;)", 2);
}

TEST(ContinueFeature, OutsideLoop) {
    programs::rejects(R"(continue;)", "continue outside");
}

TEST(ContinueFeature, NoCallerLoopLeak) {
    programs::rejects(R"(void f(){continue;}while(true){f();})", "continue outside");
}
