/// @file VoidFeature.hpp
/// @brief Allow functions that return no value.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature voidFeature();

} // namespace qilarium::language::features
