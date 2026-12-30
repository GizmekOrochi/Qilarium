/**
 * @file LiteralFeature.cpp
 * @brief Implementation of LiteralFeature in the atomic module.
 *
 * @see qilarium/assets/atomic/LiteralFeature.hpp
 */

#include "qilarium/assets/atomic/LiteralFeature.hpp"
#include "qilarium/assets/atomic/literals/LiteralParsing.hpp"

namespace qilarium::assets::atomic {

/**
 * @brief Destroys the `LiteralFeature` instance.
 */
LiteralFeature::~LiteralFeature() = default;

void LiteralFeature::reflect(Properties &property) const {
    property.bind<LiteralFeature>("id", [](const auto &f) { return f.info().id; });
    property.bind<LiteralFeature>("version", [](const auto &f) { return f.info().version; });
    property.bind<LiteralFeature>("description", [](const auto &f) { return f.info().description; });
    property.bind<LiteralFeature>(
        "nodeKind",
        [](const auto &f) { return f.info().nodeKind; },
        [](auto &feature, const auto &value) { feature.setNodeKind(value); });
    property.bind<LiteralFeature>(
        "pattern",
        [](const auto &f) { return f.info().pattern; },
        [](auto &feature, const auto &value) { feature.setPattern(value); });
    property.bind<LiteralFeature>("capabilities", [](const auto &f) { return f.info().capabilities; });
    property.bind<LiteralFeature>("requiredCapabilities", [](const auto &f) { return f.info().requiredCapabilities; });
}

void PatternLiteralFeature::setPattern(const TokenPattern &pattern) {
    const bool text{pattern.mode == TokenPatternMode::Text && !pattern.token.empty() && pattern.tokenKey.empty()};
    const bool keyed{
        (pattern.mode == TokenPatternMode::TokenKey || pattern.mode == TokenPatternMode::Suffix ||
         pattern.mode == TokenPatternMode::SuffixRegex) &&
        !pattern.tokenKey.empty() && pattern.token.empty() && !pattern.keyword};
    if ((!text && !keyed) || (pattern.mode != TokenPatternMode::Suffix && !pattern.suffix.empty()) ||
        (pattern.mode != TokenPatternMode::SuffixRegex && !pattern.suffixPattern.empty())) {
        throw std::invalid_argument("Invalid literal pattern");
    }
    auto prepared{literals::detail::prepareSuffixPattern(pattern, "PatternLiteralFeature")};
    pattern_ = std::move(prepared.pattern);
}

} // namespace qilarium::assets::atomic
