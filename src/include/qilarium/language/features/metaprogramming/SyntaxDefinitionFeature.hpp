/**
 * @file SyntaxDefinitionFeature.hpp
 * @brief Register statement aliases, handlers and infix syntax.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_METAPROGRAMMING_SYNTAXDEFINITIONFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_METAPROGRAMMING_SYNTAXDEFINITIONFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature syntaxDefinitionFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_METAPROGRAMMING_SYNTAXDEFINITIONFEATURE_HPP
