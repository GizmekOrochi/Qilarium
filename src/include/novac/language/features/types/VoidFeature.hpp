/// @file VoidFeature.hpp
/// @brief Allow functions that return no value.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature voidFeature();
} // namespace novac::language::features
