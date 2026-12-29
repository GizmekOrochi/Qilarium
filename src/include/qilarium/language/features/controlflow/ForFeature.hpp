/// @file ForFeature.hpp
/// @brief Pin the header and run iterations on independent branches.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature forFeature();

} // namespace qilarium::language::features
