/// @file LogicalFeature.hpp
/// @brief Register short-circuit boolean operations.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature logicalFeature();
} // namespace novac::language::features
