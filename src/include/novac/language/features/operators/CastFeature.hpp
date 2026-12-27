/// @file CastFeature.hpp
/// @brief Accept scalar prefix casts before trying a grouped expression.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature castFeature();
} // namespace novac::language::features
