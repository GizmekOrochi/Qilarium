/// @file FeatureDefinitionFeature.hpp
/// @brief Create, replace or remove a language contribution.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature featureDefinitionFeature();

} // namespace qilarium::language::features
