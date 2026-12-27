/// @file ScopeFeature.hpp
/// @brief Install the expression domain, grouping and block delimiters.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature scopeFeature();
} // namespace novac::language::features
