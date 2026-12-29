/// @file NativeHandleFeature.hpp
/// @brief Describe opaque host and reflection handles.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature nativeHandleFeature();

} // namespace qilarium::language::features
