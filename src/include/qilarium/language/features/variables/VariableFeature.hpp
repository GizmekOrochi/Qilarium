/// @file VariableFeature.hpp
/// @brief Enable typed local bindings and inferred declarations.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature variableFeature();

} // namespace qilarium::language::features
