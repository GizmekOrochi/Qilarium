/// @file StructFeature.hpp
/// @brief Publish a nominal structure with a computed field layout.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature structFeature();

} // namespace qilarium::language::features
