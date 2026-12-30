/**
 * @file FeatureDefinitionFeature.hpp
 * @brief Create, replace or remove a language contribution.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_METAPROGRAMMING_FEATUREDEFINITIONFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_METAPROGRAMMING_FEATUREDEFINITIONFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature featureDefinitionFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_METAPROGRAMMING_FEATUREDEFINITIONFEATURE_HPP
