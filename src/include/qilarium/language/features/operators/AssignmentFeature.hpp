/**
 * @file AssignmentFeature.hpp
 * @brief Install right-associative writes and compound assignments.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_OPERATORS_ASSIGNMENTFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_OPERATORS_ASSIGNMENTFEATURE_HPP

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/**
 * @return An independent descriptor and its installation dependencies.
 */
Feature assignmentFeature();

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_OPERATORS_ASSIGNMENTFEATURE_HPP
