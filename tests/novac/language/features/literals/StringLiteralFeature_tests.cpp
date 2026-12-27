/// @file StringLiteralFeature_tests.cpp
#include "support/Programs.hpp"

TEST(StringLiteralFeature, KeepsSemicolon) {
    programs::text(R"("a;b";)", "a;b");
}

TEST(StringLiteralFeature, CommentsInsideText) {
    programs::text(R"("// /* */";)", "// /* */");
}

TEST(StringLiteralFeature, EscapedQuote) {
    programs::integer(R"(len("a\"b");)", 3);
}

TEST(StringLiteralFeature, EmptyLiteral) {
    programs::text(R"("";)", "");
}

TEST(StringLiteralFeature, PrematureEnd) {
    programs::rejects(R"("hello;)", "Unterminated");
}
