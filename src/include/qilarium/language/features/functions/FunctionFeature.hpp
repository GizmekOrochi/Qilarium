/**
 * @file FunctionFeature.hpp
 * @brief Preserve function bodies as source ranges for later interpretation.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_FUNCTIONS_FUNCTIONFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_FUNCTIONS_FUNCTIONFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature functionFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_FUNCTIONS_FUNCTIONFEATURE_HPP
