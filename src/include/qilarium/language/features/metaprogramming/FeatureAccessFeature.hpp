/// @file FeatureAccessFeature.hpp
/// @brief Read feature descriptors in a selected revision.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature featureAccessFeature();

} // namespace qilarium::language::features
