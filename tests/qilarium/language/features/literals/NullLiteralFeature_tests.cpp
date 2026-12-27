/// @file NullLiteralFeature_tests.cpp
#include "support/Programs.hpp"

TEST(NullLiteralFeature, SynonymsCompareEqual) {
    programs::boolean(R"(null==nullptr;)", true);
}

TEST(NullLiteralFeature, PointerNotNull) {
    programs::boolean(R"(int a; int *p=&a; p==nullptr;)", false);
}

TEST(NullLiteralFeature, AssignNullAfterBinding) {
    programs::boolean(R"(int x;int *p=&x;p=null;p==null;)", true);
}

TEST(NullLiteralFeature, NullIsNotInteger) {
    programs::rejects(R"(int x=null;)", "Cannot convert");
}
