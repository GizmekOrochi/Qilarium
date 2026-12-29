/// @file ArithmeticFeature.hpp
/// @brief Install numeric operations with configurable additive precedence.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature arithmeticFeature();

} // namespace qilarium::language::features
