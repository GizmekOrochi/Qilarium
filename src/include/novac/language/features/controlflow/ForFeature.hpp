/// @file ForFeature.hpp
/// @brief Pin the header and run iterations on independent branches.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature forFeature();
} // namespace novac::language::features
