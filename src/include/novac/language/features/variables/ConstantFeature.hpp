/// @file ConstantFeature.hpp
/// @brief Require initialization and protect the binding and its subobjects.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature constantFeature();
} // namespace novac::language::features
