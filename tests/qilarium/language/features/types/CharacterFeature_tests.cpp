/// @file CharacterFeature_tests.cpp
#include "support/Programs.hpp"

TEST(CharacterFeature, ByteLayout) {
    programs::integer(R"(char c='x'; sizeof(c);)", 1);
}

TEST(CharacterFeature, PrintAsCharacter) {
    programs::output(R"(char c=90; print(c);)", "Z\n");
}

TEST(CharacterFeature, PromoteInArithmetic) {
    programs::integer(R"('C'-'A';)", 2);
}

TEST(CharacterFeature, CastChecksUpperBound) {
    programs::rejects(R"(char c=128;)", "overflow");
}
