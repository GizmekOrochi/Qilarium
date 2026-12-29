/// @file BreakFeature.hpp
/// @brief Exit the nearest loop or switch in the current call.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature breakFeature();

} // namespace qilarium::language::features
