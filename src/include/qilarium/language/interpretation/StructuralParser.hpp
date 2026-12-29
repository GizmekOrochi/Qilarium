/// @file StructuralParser.hpp
/// @brief Finds interpretation boundaries without parsing deferred bodies.
#pragma once

#include "InterpretationUnit.hpp"

#include <functional>
#include <optional>

namespace qilarium::language {

/// Finds interpretation boundaries without parsing deferred bodies.
class StructuralParser {
public:
    /// Return an absolute exclusive end offset or decline with std::nullopt.
    using BoundaryRule = std::function<std::optional<std::size_t>(const InterpretationUnit &, std::size_t)>;

    /// Try this rule after previously added rules and before the default scanner.
    void add(BoundaryRule rule);
    // Empty result denotes end of input; invalid boundaries raise a diagnostic.
    /// Skip trivia and return one nonempty range. Invalid offsets throw.
    std::optional<InterpretationUnit> next(const InterpretationUnit &remaining) const;

private:
    std::vector<BoundaryRule> rules_{};
};

} // namespace qilarium::language
