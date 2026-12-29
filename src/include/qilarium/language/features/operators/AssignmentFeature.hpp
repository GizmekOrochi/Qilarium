/// @file AssignmentFeature.hpp
/// @brief Install right-associative writes and compound assignments.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature assignmentFeature();

} // namespace qilarium::language::features
