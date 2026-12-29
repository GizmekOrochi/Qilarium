/// @file LanguageBuilder.hpp
/// @brief Validates dependencies and installs contributions in dependency order.
#pragma once

#include "LanguageDefinition.hpp"
#include "PreparedLanguage.hpp"

namespace qilarium::language {

/// Validates dependencies and installs contributions in dependency order.
class LanguageBuilder {
public:
    /// Snapshot a contribution. Duplicate identifiers are rejected.
    LanguageBuilder &add(Feature feature);

    /// Erase a contribution before validating the remaining dependencies.
    LanguageBuilder &remove(std::string_view id);

    /// Freeze and validate the dependency graph without installing callbacks.
    LanguageDefinition build() const;

    /// Install engine descriptors and asset callbacks in a fresh context.
    static std::shared_ptr<const PreparedLanguage> materialize(VersionId version, const LanguageDefinition &definition);

private:
    LanguageDefinition::Features features_{};
};

} // namespace qilarium::language
