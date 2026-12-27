// Finds interpretation boundaries without parsing deferred bodies.
#pragma once
#include "InterpretationUnit.hpp"
#include <functional>
#include <optional>

namespace novac::language {
/// Finds interpretation boundaries without parsing deferred bodies.
class StructuralParser {
public:
    using BoundaryRule = std::function<std::optional<std::size_t>(const InterpretationUnit&, std::size_t)>;
    void add(BoundaryRule rule);
    // Empty result denotes end of input; invalid boundaries raise a diagnostic.
    std::optional<InterpretationUnit> next(const InterpretationUnit& remaining) const;
private:
    std::vector<BoundaryRule> rules_;
};
} // namespace novac::language
