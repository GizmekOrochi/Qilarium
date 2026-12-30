/**
 * @file PropertyAccessFeature.hpp
 * @brief Access reflected values with member syntax.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_REFLECTION_PROPERTYACCESSFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_REFLECTION_PROPERTYACCESSFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature propertyAccessFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_REFLECTION_PROPERTYACCESSFEATURE_HPP
