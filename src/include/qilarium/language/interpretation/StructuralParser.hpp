/**
 * @file StructuralParser.hpp
 * @brief Finds interpretation boundaries without parsing deferred bodies.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_STRUCTURALPARSER_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_STRUCTURALPARSER_HPP

#include "InterpretationUnit.hpp"

#include <functional>
#include <optional>

namespace qilarium::language {

/**
 * @class StructuralParser
 * @brief Finds interpretation boundaries without parsing deferred bodies.
 */
class StructuralParser {
public:
    /**
     * @brief Return an absolute exclusive end offset or decline with std::nullopt.
     */
    using BoundaryRule = std::function<std::optional<std::size_t>(const InterpretationUnit &, std::size_t)>;

    /**
     * @brief Try this rule after previously added rules and before the default scanner.
     */
    void add(BoundaryRule rule);
    // Empty result denotes end of input; invalid boundaries raise a diagnostic.
    /**
     * @brief Skip trivia and return one nonempty range. Invalid offsets throw.
     */
    std::optional<InterpretationUnit> next(const InterpretationUnit &remaining) const;

private:
    std::vector<BoundaryRule> rules_{};
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_STRUCTURALPARSER_HPP
