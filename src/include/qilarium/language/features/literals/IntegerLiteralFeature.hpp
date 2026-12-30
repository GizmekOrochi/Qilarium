/**
 * @file IntegerLiteralFeature.hpp
 * @brief Read a integer literal in the active expression domain.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_LITERALS_INTEGERLITERALFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_LITERALS_INTEGERLITERALFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature integerLiteralFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_LITERALS_INTEGERLITERALFEATURE_HPP
