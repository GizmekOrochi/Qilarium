/// @file GetFeature.hpp
/// @brief List property names or read an individual property.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature getFeature();

} // namespace qilarium::language::features
