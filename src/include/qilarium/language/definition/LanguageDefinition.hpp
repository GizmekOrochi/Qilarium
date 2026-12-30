/**
 * @file LanguageDefinition.hpp
 * @brief Immutable published set of language contributions.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_LANGUAGEDEFINITION_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_LANGUAGEDEFINITION_HPP

#include "Feature.hpp"

#include <map>
#include <string_view>

namespace qilarium::language {

/**
 * @class LanguageDefinition
 * @brief Immutable published set of language contributions.
 */
class LanguageDefinition {
public:
    using Features = std::map<FeatureId, Feature, std::less<>>;

    /**
     * @brief Check descriptor names, missing prerequisites and cycles.
     */
    explicit LanguageDefinition(Features features);

    /**
     * @brief Return contributions ordered by identifier.
     */
    const Features &features() const noexcept;

    /**
     * @brief Look up a required feature or throw std::out_of_range.
     */
    const Feature &get(std::string_view id) const;

private:
    Features features_{};
    // External installers can have side effects and must run on every publication.
    bool standard_{};
    friend LanguageDefinition standardLanguage();
    friend class VersionHistory;
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_LANGUAGEDEFINITION_HPP
