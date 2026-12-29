/// @file LiteralParsing_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/assets/atomic/literals/LiteralParsing.hpp>
#include <climits>

using namespace qilarium::assets::atomic;
using namespace literals::detail;

TEST(LiteralParsing, SignedLimits) {
    for (int n : {INT_MIN, -1, 0, INT_MAX}) {
        CHECK_EQ(parseInteger(std::to_string(n), "test"), n);
    }
}

TEST(LiteralParsing, IntegerRequiresFullConsumption) {
    for (auto s : {"", " ", "+1", "2 ", "5.0", "7i", "0x12"}) {
        CHECK(rejected([&] { parseInteger(s, "int"); }, "int: invalid integer"));
    }
}

TEST(LiteralParsing, OverflowReportsOwner) {
    CHECK(rejected([] { parseInteger(std::string(100, '9'), "nat"); }, "nat: integer literal out of range"));
}

TEST(LiteralParsing, ExponentWithSign) {
    CHECK_EQ(parseFloat("-1.25e+2", "float"), -125.0);
    CHECK_EQ(parseFloat("25E-2", "float"), 0.25);
}

TEST(LiteralParsing, MalformedFloat) {
    for (auto s : {"1e", "1.2.3", "12f", ""}) {
        CHECK(rejected([&] { parseFloat(s, "f"); }, "invalid floating-point"));
    }
}

TEST(LiteralParsing, FloatOverflow) {
    CHECK(rejected([] { parseFloat("1e9999", "float"); }, "out of range"));
}

TEST(LiteralParsing, InvalidRegexRejectedDuringPreparation) {
    CHECK(rejected(
        [] { prepareSuffixPattern(TokenPattern::suffixRegex("$int", "["), "uint"); }, "uint: invalid suffix regex"));
}

TEST(LiteralParsing, RegexMatchesWholeSuffix) {
    auto rule{prepareSuffixPattern(TokenPattern::suffixRegex("$int", "u(8|16)"), "uint")};
    qilarium::token::Token token{};
    token.suffix = "u16";
    validateSuffix(rule, token, "uint");
    token.suffix = "u16x";
    CHECK(rejected([&] { validateSuffix(rule, token, "uint"); }, "does not match"));
}

TEST(LiteralParsing, ExactSuffixIsCaseSensitive) {
    auto rule{prepareSuffixPattern(TokenPattern::suffixed("$int", "ms"), "time")};
    qilarium::token::Token token{};
    token.suffix = "ms";
    validateSuffix(rule, token, "time");
    token.suffix = "MS";
    CHECK(rejected([&] { validateSuffix(rule, token, "time"); }, "expected suffix"));
}
