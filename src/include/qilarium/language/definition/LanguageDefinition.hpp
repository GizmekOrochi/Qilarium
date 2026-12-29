/// @file LanguageDefinition.hpp
/// @brief Immutable published set of language contributions.
#pragma once

#include "Feature.hpp"

#include <map>
#include <string_view>

namespace qilarium::language {

/// Immutable published set of language contributions.
class LanguageDefinition {
public:
    using Features = std::map<FeatureId, Feature, std::less<>>;

    /// Check descriptor names, missing prerequisites and cycles.
    explicit LanguageDefinition(Features features);

    /// Return contributions ordered by identifier.
    const Features &features() const noexcept;

    /// Look up a required feature or throw std::out_of_range.
    const Feature &get(std::string_view id) const;

private:
    Features features_{};
    // External installers can have side effects and must run on every publication.
    bool standard_{};
    friend LanguageDefinition standardLanguage();
    friend class VersionHistory;
};

} // namespace qilarium::language
