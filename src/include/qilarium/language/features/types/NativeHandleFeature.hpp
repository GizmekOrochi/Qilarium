/**
 * @file NativeHandleFeature.hpp
 * @brief Describe opaque host and reflection handles.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_TYPES_NATIVEHANDLEFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_TYPES_NATIVEHANDLEFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature nativeHandleFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_TYPES_NATIVEHANDLEFEATURE_HPP
