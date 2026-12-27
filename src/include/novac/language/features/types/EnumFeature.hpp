/// @file EnumFeature.hpp
/// @brief Bind enumeration constants using the active integer layout.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature enumFeature();
} // namespace novac::language::features
