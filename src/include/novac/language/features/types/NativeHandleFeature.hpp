/// @file NativeHandleFeature.hpp
/// @brief Describe opaque host and reflection handles.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature nativeHandleFeature();
} // namespace novac::language::features
