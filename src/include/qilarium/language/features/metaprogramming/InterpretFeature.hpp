/**
 * @file InterpretFeature.hpp
 * @brief Execute a nested source string in a selected revision.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_METAPROGRAMMING_INTERPRETFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_METAPROGRAMMING_INTERPRETFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature interpretFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_METAPROGRAMMING_INTERPRETFEATURE_HPP
