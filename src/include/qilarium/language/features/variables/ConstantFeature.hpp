/**
 * @file ConstantFeature.hpp
 * @brief Require initialization and protect the binding and its subobjects.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_VARIABLES_CONSTANTFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_VARIABLES_CONSTANTFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature constantFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_VARIABLES_CONSTANTFEATURE_HPP
