/// @file IntegerFeature.hpp
/// @brief Define the signed integer layout, initially 32 bits.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature integerFeature();
} // namespace novac::language::features
