/// @file ExportFeature.hpp
/// @brief Publish a named module binding while retaining private dependencies.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature exportFeature();

} // namespace qilarium::language::features
