/// @file ComparisonFeature_tests.cpp
#include "support/Programs.hpp"

TEST(ComparisonFeature, EqualityAfterArithmetic) {
    programs::boolean(R"(6*7==42;)", true);
}

TEST(ComparisonFeature, ChainedLogic) {
    programs::boolean(R"(1<2 && 2<3;)", true);
}

TEST(ComparisonFeature, FloatAndInteger) {
    programs::boolean(R"(2.0==2;)", true);
}

TEST(ComparisonFeature, StringInequality) {
    programs::boolean(R"("a"!="a";)", false);
}

TEST(ComparisonFeature, OrderingEqualityBoundary) {
    programs::boolean(R"(3>=3 && 3<=3;)", true);
}
