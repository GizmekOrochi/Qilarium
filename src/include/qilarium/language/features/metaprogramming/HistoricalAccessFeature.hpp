/// @file HistoricalAccessFeature.hpp
/// @brief Resolve qualified names in the specified historical revision.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature historicalAccessFeature();

} // namespace qilarium::language::features
