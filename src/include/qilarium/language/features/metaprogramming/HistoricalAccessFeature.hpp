/**
 * @file HistoricalAccessFeature.hpp
 * @brief Resolve qualified names in the specified historical revision.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_METAPROGRAMMING_HISTORICALACCESSFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_METAPROGRAMMING_HISTORICALACCESSFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature historicalAccessFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_METAPROGRAMMING_HISTORICALACCESSFEATURE_HPP
