/// @file GetFeature.hpp
/// @brief List property names or read an individual property.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature getFeature();
} // namespace novac::language::features
