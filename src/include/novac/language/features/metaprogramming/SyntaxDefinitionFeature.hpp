/// @file SyntaxDefinitionFeature.hpp
/// @brief Register statement aliases, handlers and infix syntax.
#pragma once
#include "../../definition/Feature.hpp"

namespace novac::language::features {
/// @return An independent descriptor and its installation dependencies.
Feature syntaxDefinitionFeature();
} // namespace novac::language::features
