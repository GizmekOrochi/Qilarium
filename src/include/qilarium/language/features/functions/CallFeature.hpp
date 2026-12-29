/// @file CallFeature.hpp
/// @brief Parse arguments and dispatch to user or native functions.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature callFeature();

} // namespace qilarium::language::features
