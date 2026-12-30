/**
 * @file ContinueFeature.hpp
 * @brief Advance the nearest loop and run the for step if present.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_CONTROLFLOW_CONTINUEFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_CONTROLFLOW_CONTINUEFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature continueFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_CONTROLFLOW_CONTINUEFEATURE_HPP
