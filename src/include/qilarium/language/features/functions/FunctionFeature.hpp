/// @file FunctionFeature.hpp
/// @brief Preserve function bodies as source ranges for later interpretation.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature functionFeature();

} // namespace qilarium::language::features
