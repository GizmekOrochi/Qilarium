/// @file CharacterLiteralFeature_tests.cpp
#include "support/Programs.hpp"

TEST(CharacterLiteralFeature, EscapedTab) {
    programs::integer(R"('\t';)", 9);
}

TEST(CharacterLiteralFeature, EscapedSlash) {
    programs::integer(R"('\\';)", 92);
}

TEST(CharacterLiteralFeature, EscapedQuote) {
    programs::integer(R"('\'';)", 39);
}

TEST(CharacterLiteralFeature, CharBraceDoesNotCloseBlock) {
    programs::integer(R"(if(true){return '}';})", 125);
}

TEST(CharacterLiteralFeature, MultiByteLiteralRejected) {
    programs::rejects(R"('ab';)", "one character");
}

TEST(CharacterLiteralFeature, EmptyLiteralRejected) {
    programs::rejects(R"('';)", "Invalid character");
}
