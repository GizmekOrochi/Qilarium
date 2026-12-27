/// @file HistoricalAccessFeature.hpp
/// @brief Resolve qualified names in the specified historical revision.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature historicalAccessFeature();
} // namespace novac::language::features
