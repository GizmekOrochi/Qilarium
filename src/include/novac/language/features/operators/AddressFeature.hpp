/// @file AddressFeature.hpp
/// @brief Register unary address-of and checked pointer dereferencing.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature addressFeature();
} // namespace novac::language::features
