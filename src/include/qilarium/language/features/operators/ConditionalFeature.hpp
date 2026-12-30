/**
 * @file ConditionalFeature.hpp
 * @brief Select one of two deferred expression branches.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_OPERATORS_CONDITIONALFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_OPERATORS_CONDITIONALFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature conditionalFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_OPERATORS_CONDITIONALFEATURE_HPP
