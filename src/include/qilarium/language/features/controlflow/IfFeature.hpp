/// @file IfFeature.hpp
/// @brief Select a deferred body and its optional alternative.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature ifFeature();

} // namespace qilarium::language::features
