/**
 * @file TypeAliasFeature.hpp
 * @brief Resolve a typedef to its underlying revision.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_TYPES_TYPEALIASFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_TYPES_TYPEALIASFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature typeAliasFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_TYPES_TYPEALIASFEATURE_HPP
