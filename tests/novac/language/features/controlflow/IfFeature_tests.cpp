/// @file IfFeature_tests.cpp
#include "support/Programs.hpp"

TEST(IfFeature, NoOtherwise) {
    programs::integer(R"(int s=0;if(false)s++;s;)", 0);
}

TEST(IfFeature, DanglingElse) {
    programs::integer(R"(int n=0;if(true)if(false)n=5;else n=7;n;)", 7);
}

TEST(IfFeature, ElseIfChain) {
    programs::integer(R"(if(false)return 1;else if(true)return 2;else return 3;)", 2);
}

TEST(IfFeature, StringContainsBrace) {
    programs::text(R"(if(true){return "x}y";}return "";)", "x}y");
}

TEST(IfFeature, DeadExpressionSkipped) {
    programs::integer(R"(if(false){1/0;}return 2;)", 2);
}
