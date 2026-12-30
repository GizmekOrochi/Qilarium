/**
 * @file LanguageAccessFeature.hpp
 * @brief Access branch handles, fork, activate and merge operations.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_METAPROGRAMMING_LANGUAGEACCESSFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_METAPROGRAMMING_LANGUAGEACCESSFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature languageAccessFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_METAPROGRAMMING_LANGUAGEACCESSFEATURE_HPP
