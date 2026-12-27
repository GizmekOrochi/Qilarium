/// @file AssignmentFeature_tests.cpp
#include "support/Programs.hpp"

TEST(AssignmentFeature, RightAssociative) {
    programs::integer(R"(int a,b,c; a=b=c=7;100*a+10*b+c;)", 777);
}

TEST(AssignmentFeature, CompoundOrder) {
    programs::integer(R"(int n=5;n+=3;n*=2;n;)", 16);
}

TEST(AssignmentFeature, DivisionAssignment) {
    programs::integer(R"(int n=9; n/=4; n;)", 2);
}

TEST(AssignmentFeature, NonLvalueRejected) {
    programs::rejects(R"((1+2)=9;)", "lvalue");
}

TEST(AssignmentFeature, ConstTargetRejected) {
    programs::rejects(R"(const int n=2; n+=1;)", "constant");
}
