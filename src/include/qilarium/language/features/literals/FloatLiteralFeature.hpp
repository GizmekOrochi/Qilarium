/**
 * @file FloatLiteralFeature.hpp
 * @brief Read a float literal in the active expression domain.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_LITERALS_FLOATLITERALFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_LITERALS_FLOATLITERALFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature floatLiteralFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_LITERALS_FLOATLITERALFEATURE_HPP
