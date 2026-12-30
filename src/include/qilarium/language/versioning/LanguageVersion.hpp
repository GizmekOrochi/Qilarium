/**
 * @file LanguageVersion.hpp
 * @brief Identifies an immutable language revision and its delta.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_VERSIONING_LANGUAGEVERSION_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_VERSIONING_LANGUAGEVERSION_HPP

#include "../definition/LanguageDefinition.hpp"

#include <cstdint>
#include <optional>

namespace qilarium::language {

/**
 * @brief Identifies an immutable language revision and its delta.
 */
using VersionId = std::uint64_t;

/**
 * @struct FeatureChange
 * @brief One feature insertion, replacement or removal.
 */
struct FeatureChange {
    FeatureId id{}; /**< Stable key of the edited contribution. */
    std::optional<Feature> replacement{}; /**< New descriptor and installer, or an empty optional to remove the feature. */
};

using LanguageDelta = std::vector<FeatureChange>;

/**
 * @struct LanguageVersion
 * @brief A published node in the language history.
 */
struct LanguageVersion {
    VersionId id{}; /**< Identifier local to this history. */
    std::vector<VersionId> parents{}; /**< No parents at V0, one for a fork, two for a merge. */
    LanguageDelta delta{}; /**< Changes relative to the first parent. */
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_VERSIONING_LANGUAGEVERSION_HPP
