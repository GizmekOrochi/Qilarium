/// @file LanguageVersion.hpp
/// @brief Identifies an immutable language revision and its delta.
#pragma once

#include "../definition/LanguageDefinition.hpp"

#include <cstdint>
#include <optional>

namespace qilarium::language {

/// Identifies an immutable language revision and its delta.
using VersionId = std::uint64_t;

struct FeatureChange {
    FeatureId id{};
    std::optional<Feature> replacement{}; // Empty means removal.
};

using LanguageDelta = std::vector<FeatureChange>;

struct LanguageVersion {
    VersionId id{};
    std::vector<VersionId> parents{};
    LanguageDelta delta{};
};

} // namespace qilarium::language
