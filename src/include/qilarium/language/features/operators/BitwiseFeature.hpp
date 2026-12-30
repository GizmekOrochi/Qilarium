/**
 * @file BitwiseFeature.hpp
 * @brief Install shifts and integer bitwise operations.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_OPERATORS_BITWISEFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_OPERATORS_BITWISEFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature bitwiseFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_OPERATORS_BITWISEFEATURE_HPP
