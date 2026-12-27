/// @file BooleanFeature_tests.cpp
#include "support/Programs.hpp"

TEST(BooleanFeature, ZeroInitialized) {
    programs::boolean(R"(bool ok; ok;)", false);
}

TEST(BooleanFeature, LogicalNegation) {
    programs::boolean(R"(bool ok=false; !ok;)", true);
}

TEST(BooleanFeature, ConversionFromNonzero) {
    programs::boolean(R"(bool ok=-3; ok;)", true);
}

TEST(BooleanFeature, AssignmentStaysBoolean) {
    programs::boolean(R"(bool ok=true; ok=0; ok;)", false);
}
