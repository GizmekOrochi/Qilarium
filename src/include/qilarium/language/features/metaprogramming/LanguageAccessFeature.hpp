/// @file LanguageAccessFeature.hpp
/// @brief Access branch handles, fork, activate and merge operations.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature languageAccessFeature();

} // namespace qilarium::language::features
