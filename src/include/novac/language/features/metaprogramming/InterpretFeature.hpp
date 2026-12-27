/// @file InterpretFeature.hpp
/// @brief Execute a nested source string in a selected revision.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature interpretFeature();
} // namespace novac::language::features
