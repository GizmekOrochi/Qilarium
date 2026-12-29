/// @file ConditionalFeature.hpp
/// @brief Select one of two deferred expression branches.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature conditionalFeature();

} // namespace qilarium::language::features
