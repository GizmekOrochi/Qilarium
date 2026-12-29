/// @file TypeRevision.hpp
/// @brief Identifies a type definition independently of its short name.
#pragma once

#include "LanguageVersion.hpp"

#include <compare>

namespace qilarium::language {

struct TypeRevision {
    VersionId introducedIn{};
    FeatureId definition{};
    std::string name{};
    auto operator<=>(const TypeRevision &) const = default;
};

} // namespace qilarium::language
