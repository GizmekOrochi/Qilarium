/// @file ReflectFeature.hpp
/// @brief Expose a non-owning reflection handle to a program binding.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature reflectFeature();

} // namespace qilarium::language::features
