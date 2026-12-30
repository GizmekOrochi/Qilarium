/**
 * @file CharacterLiteralFeature.hpp
 * @brief Read a character literal in the active expression domain.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_LITERALS_CHARACTERLITERALFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_LITERALS_CHARACTERLITERALFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature characterLiteralFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_LITERALS_CHARACTERLITERALFEATURE_HPP
