/// @file SetFeature.hpp
/// @brief Write a checked program cell or publish a changed descriptor.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature setFeature();
} // namespace novac::language::features
