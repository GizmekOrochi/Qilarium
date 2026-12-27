/// @file VariableFeature.hpp
/// @brief Enable typed local bindings and inferred declarations.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature variableFeature();
} // namespace novac::language::features
