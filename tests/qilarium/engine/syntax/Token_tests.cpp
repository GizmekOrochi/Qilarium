/// @file Token_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/engine/syntax/Token.hpp>
#include <Qilarium.hpp>

using namespace qilarium;

TEST(Token, DecodedStringIsNotAClosingDelimiter) {
    token::Token t{};
    t.kind = token::Kind::String;
    t.text = "}";
    t.rawText = "\"}\"";
    CHECK_EQ(t.syntaxText(), "\"}\"");
}

TEST(Token, IdentifierUsesItsDecodedSpelling) {
    token::Token t{};
    t.kind = token::Kind::Identifier;
    t.text = "canonical";
    t.rawText = "original";
    CHECK_EQ(t.syntaxText(), "canonical");
}

TEST(Token, DistinguishEndAndEmptyString) {
    controllers::EngineController engine{};
    auto tokens{engine.tokenize("\"\"")};
    CHECK_EQ(tokens.size(), 2u);
    CHECK(tokens[0].kind == token::Kind::String);
    CHECK(tokens[1].kind == token::Kind::End);
    CHECK(tokens[0].text.empty());
    CHECK_EQ(tokens[0].syntaxText(), "\"\"");
}
