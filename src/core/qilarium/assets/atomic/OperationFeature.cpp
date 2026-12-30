/**
 * @file OperationFeature.cpp
 * @brief Implementation of OperationFeature in the atomic module.
 *
 * @see qilarium/assets/atomic/OperationFeature.hpp
 */

#include "qilarium/assets/atomic/OperationFeature.hpp"

#include <limits>

namespace qilarium::assets::atomic {

/**
 * @brief Destroys the `OperationFeature` instance.
 */
OperationFeature::~OperationFeature() = default;

void OperationFeature::reflect(Properties &property) const {
    property.bind<OperationFeature>("id", [](const auto &f) { return f.info().id; });
    property.bind<OperationFeature>("version", [](const auto &f) { return f.info().version; });
    property.bind<OperationFeature>("description", [](const auto &f) { return f.info().description; });
    property.bind<OperationFeature>("arity", [](const auto &f) { return f.info().arity; });
    property.bind<OperationFeature>(
        "pattern",
        [](const auto &f) { return f.info().pattern; },
        [](auto &feature, const auto &value) { feature.setPattern(value); });
    property.bind<OperationFeature>(
        "precedence",
        [](const auto &f) { return f.info().precedence; },
        [](auto &feature, const auto &value) { feature.setPrecedence(value); });
    property.bind<OperationFeature>(
        "associativity",
        [](const auto &f) { return f.info().associativity; },
        [](auto &feature, auto value) { feature.setAssociativity(value); });
    property.bind<OperationFeature>("capabilities", [](const auto &f) { return f.info().capabilities; });
    property.bind<OperationFeature>(
        "requiredCapabilities", [](const auto &f) { return f.info().requiredCapabilities; });
}

ConfigurableOperation::ConfigurableOperation(TokenPattern pattern, int precedence, parser::Associativity associativity)
    : pattern_{std::move(pattern)}, precedence_{precedence}, associativity_{associativity} {
    setPrecedence(precedence);
}

void ConfigurableOperation::setPattern(const TokenPattern &pattern) {
    const bool text{pattern.mode == TokenPatternMode::Text && !pattern.token.empty() && pattern.tokenKey.empty()};
    const bool key{
        pattern.mode == TokenPatternMode::TokenKey && !pattern.tokenKey.empty() && pattern.token.empty() &&
        !pattern.keyword};
    if ((!text && !key) || !pattern.suffix.empty() || !pattern.suffixPattern.empty()) {
        throw std::invalid_argument("Expected an operator token or token key");
    }
    pattern_ = TokenPattern{pattern};
}

void ConfigurableOperation::setPrecedence(int precedence) {
    if (precedence < 0 || precedence == std::numeric_limits<int>::max()) {
        throw std::invalid_argument("Invalid operator precedence");
    }
    precedence_ = precedence;
}

void ConfigurableOperation::setAssociativity(parser::Associativity value) {
    if (info().arity != OperationArity::Binary) {
        throw std::logic_error("Only binary operators have configurable associativity");
    }
    if (value != parser::Associativity::Left && value != parser::Associativity::Right &&
        value != parser::Associativity::None) {
        throw std::invalid_argument("Invalid operator associativity");
    }
    associativity_ = value;
}

} // namespace qilarium::assets::atomic
