/// @file FunctionTypeFeature.hpp
/// @brief Allow a function to be stored and called through a variable.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature functionTypeFeature();
} // namespace novac::language::features
