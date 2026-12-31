/**
 * @file SourceRanges.hpp
 * @brief Byte offsets in immutable sources. No language tokens are produced here.
 */
#pragma once

#include <qilarium/language/interpretation/InterpretationUnit.hpp>
#include <string_view>
#include <stdexcept>
#include <cctype>
#include <vector>

namespace qilarium::language::detail {

using Unit = InterpretationUnit;
using Text = std::string_view;

inline Text text(const Unit &u) {
    if (!u.source || u.begin > u.end || u.end > u.source->text.size()) {
        throw std::invalid_argument("Invalid interpretation range");
    }
    return Text(u.source->text).substr(u.begin, u.end - u.begin);
}

inline Unit slice(const Unit &u, Text part) {
    auto offset{static_cast<std::size_t>(part.data() - u.source->text.data())};
    return {u.source, offset, offset + part.size()};
}

inline bool ident(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}

inline bool starts(Text input, Text word) {
    return input.starts_with(word) && (input.size() == word.size() || !ident(input[word.size()]));
}

std::size_t skip(Text input, std::size_t at = 0);

inline Text clean(Text input) {
    input.remove_prefix(skip(input));
    while (!input.empty() && std::isspace(static_cast<unsigned char>(input.back()))) {
        input.remove_suffix(1);
    }
    return input;
}

inline Text word(Text &input) {
    input = clean(input);
    std::size_t n{};
    while (n < input.size() && ident(input[n])) {
        ++n;
    }
    if (!n || std::isdigit(static_cast<unsigned char>(input.front()))) {
        throw std::invalid_argument("Expected identifier");
    }
    auto result{input.substr(0, n)};
    input = clean(input.substr(n));
    return result;
}

/**
 * @brief Consume a Vn::T, Vn::type::T or Vn::types::T suffix after the revision word.
 */
inline Text historicalType(Text &tail) {
    tail = clean(tail.substr(2));
    if (tail.starts_with("types::")) {
        tail = clean(tail.substr(7));
    } else if (tail.starts_with("type::")) {
        tail = clean(tail.substr(6));
    }
    return word(tail);
}

/**
 * @brief Return the matching delimiter's index. Ignore quoted delimiters and comments.
 */
std::size_t matching(Text input, std::size_t at);

/**
 * @brief Remove a parenthesized or braced group and return its interior.
 */
Text group(Text &input, char delimiter);

/**
 * @brief Split at top-level separators. Empty components are significant in for headers.
 */
std::vector<Text> split(Text input, char delimiter);

/**
 * @brief Find the end of one statement including any associated else or do-while tail.
 */
std::size_t boundary(Text input, std::size_t depth = 0);

} // namespace qilarium::language::detail
