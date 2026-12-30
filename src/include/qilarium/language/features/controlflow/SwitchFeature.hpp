/**
 * @file SwitchFeature.hpp
 * @brief Read a switch literal in the active expression domain.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_CONTROLFLOW_SWITCHFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_CONTROLFLOW_SWITCHFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature switchFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_CONTROLFLOW_SWITCHFEATURE_HPP
