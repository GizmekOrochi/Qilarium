/// @file SyntaxDefinitionFeature.hpp
/// @brief Register statement aliases, handlers and infix syntax.
#pragma once

#include "../../definition/Feature.hpp"

namespace qilarium::language::features {

/// @return An independent descriptor and its installation dependencies.
Feature syntaxDefinitionFeature();

} // namespace qilarium::language::features
