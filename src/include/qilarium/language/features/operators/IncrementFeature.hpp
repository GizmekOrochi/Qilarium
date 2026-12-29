/// @file IncrementFeature.hpp
/// @brief Install prefix and postfix increment and decrement.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature incrementFeature();

} // namespace qilarium::language::features
