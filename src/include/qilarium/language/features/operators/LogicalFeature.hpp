/// @file LogicalFeature.hpp
/// @brief Register short-circuit boolean operations.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature logicalFeature();

} // namespace qilarium::language::features
