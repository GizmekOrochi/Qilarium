/**
 * @file LiteralParsing.hpp
 * @brief Prepares data for `prepareSuffixPattern`.
 *
 * Declares PreparedSuffixPattern.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_ATOMIC_LITERALS_LITERALPARSING_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_ATOMIC_LITERALS_LITERALPARSING_HPP

#include "qilarium/assets/atomic/AtomicPattern.hpp"
#include "qilarium/engine/syntax/Token.hpp"

#include <charconv>
#include <sstream>
#include <locale>
#include <cmath>
#include <memory>
#include <regex>
#include <stdexcept>
#include <string>
#include <system_error>

namespace qilarium::assets::atomic::literals::detail {

struct PreparedSuffixPattern {
    TokenPattern pattern{};
    std::shared_ptr<const std::regex> regex{};
};

/**
 * @brief Prepare a token pattern for suffix validation.
 *
 * @param pattern Token rule whose suffix policy is being compiled.
 * @param owner Owner used to identify the origin of a diagnostic.
 */
inline PreparedSuffixPattern prepareSuffixPattern(TokenPattern pattern, const std::string &owner) {
    PreparedSuffixPattern prepared{std::move(pattern), {}};
    if (prepared.pattern.mode == TokenPatternMode::SuffixRegex) {
        try {
            prepared.regex = std::make_shared<const std::regex>(prepared.pattern.suffixPattern);
        } catch (const std::regex_error &error) {
            throw std::runtime_error(
                owner + ": invalid suffix regex '" + prepared.pattern.suffixPattern + "': " + error.what());
        }
    }
    return prepared;
}

/**
 * @brief Reject literal suffixes outside the prepared token policy.
 *
 * @param prepared Suffix constraints prepared for the literal reader.
 * @param item Token carrying the suffix to check.
 * @param owner Owner used to identify the origin of a diagnostic.
 */
inline void validateSuffix(const PreparedSuffixPattern &prepared, const token::Token &item, const std::string &owner) {
    const TokenPattern &pattern{prepared.pattern};
    if (pattern.mode == TokenPatternMode::Suffix) {
        if (item.suffix != pattern.suffix) {
            throw std::runtime_error(owner + ": expected suffix '" + pattern.suffix + "', got '" + item.suffix + "'");
        }

        return;
    }
    if (pattern.mode == TokenPatternMode::SuffixRegex &&
        (!prepared.regex || !std::regex_match(item.suffix, *prepared.regex))) {
        throw std::runtime_error(
            owner + ": suffix '" + item.suffix + "' does not match regex '" + pattern.suffixPattern + "'");
    }
}

/**
 * @brief Parse the integer spelling and check the representable range.
 *
 * @param text Complete spelling of the numeric literal.
 * @param owner Owner used to identify the origin of a diagnostic.
 */
inline int parseInteger(const std::string &text, const std::string &owner) {
    int value{};
    const char *first{text.data()};
    const char *last{first + text.size()};
    const auto [ptr, ec]{std::from_chars(first, last, value)};
    if (ec == std::errc::result_out_of_range) {
        throw std::runtime_error(owner + ": integer literal out of range: '" + text + "'");
    }

    if (ec != std::errc{} || ptr != last) {
        throw std::runtime_error(owner + ": invalid integer literal: '" + text + "'");
    }

    return value;
}

/**
 * @brief Parse a floating-point spelling.
 *
 * @param text Complete spelling of the numeric literal.
 * @param owner Owner used to identify the origin of a diagnostic.
 */
inline double parseFloat(const std::string &text, const std::string &owner) {
    double value{};
    std::istringstream input{text};
    input.imbue(std::locale::classic());
    input >> std::noskipws >> value;
    if (!input || input.peek() != std::char_traits<char>::eof() || !std::isfinite(value)) {
        throw std::runtime_error(owner + ": invalid floating-point literal or out of range: '" + text + "'");
    }

    return value;
}

} // namespace qilarium::assets::atomic::literals::detail

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_ATOMIC_LITERALS_LITERALPARSING_HPP
