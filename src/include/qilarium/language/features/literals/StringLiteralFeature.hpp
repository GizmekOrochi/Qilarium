/**
 * @file StringLiteralFeature.hpp
 * @brief Read a string literal in the active expression domain.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_LITERALS_STRINGLITERALFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_LITERALS_STRINGLITERALFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature stringLiteralFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_LITERALS_STRINGLITERALFEATURE_HPP
