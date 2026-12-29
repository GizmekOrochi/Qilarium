/// @file ImportFeature.hpp
/// @brief Resolve a module and bind its explicit exports once per scope.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature importFeature();

} // namespace qilarium::language::features
