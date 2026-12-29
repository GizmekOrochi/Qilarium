/// @file TypeAliasFeature.hpp
/// @brief Resolve a typedef to its underlying revision.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature typeAliasFeature();

} // namespace qilarium::language::features
