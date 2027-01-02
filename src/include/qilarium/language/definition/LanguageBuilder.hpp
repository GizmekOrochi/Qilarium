/**
 * @file LanguageBuilder.hpp
 * @brief Validates dependencies and installs contributions in dependency order.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_LANGUAGEBUILDER_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_LANGUAGEBUILDER_HPP

#include "LanguageDefinition.hpp"
#include "PreparedLanguage.hpp"

namespace qilarium::language {

/**
 * @class LanguageBuilder
 * @brief Validates dependencies and installs contributions in dependency order.
 */
class LanguageBuilder {
public:
    /**
     * @brief Snapshot a contribution. Duplicate identifiers are rejected.
     *
     * @param[in] feature Contribution to snapshot under its definition name.
     * @return This builder for chaining.
     * @throws std::invalid_argument If the identifier is already registered.
     */
    LanguageBuilder &add(Feature feature);

    /**
     * @brief Erase a contribution before validating the remaining dependencies.
     *
     * @param[in] id Identifier to erase.
     * @return This builder for chaining.
     * @throws std::out_of_range If the identifier is unknown.
     */
    LanguageBuilder &remove(std::string_view id);

    /**
     * @brief Freeze and validate the dependency graph without installing callbacks.
     */
    LanguageDefinition build() const;

    /**
     * @brief Install engine descriptors and asset callbacks in a fresh context.
     *
     * @param[in] version Published identity to attach to the prepared rules.
     * @param[in] definition Features whose descriptors and installation callbacks populate a fresh context.
     * @return Shared immutable rules after type finalization and syntax validation.
     */
    static std::shared_ptr<const PreparedLanguage> materialize(VersionId version, const LanguageDefinition &definition);

    /**
     * @brief Install a snapshot with a custom type qualifier for signature binding.
     * @param[in] version Identity of the prepared rules.
     * @param[in] definition Contributions to install.
     * @param[in] qualify Resolve a type name during binding. An empty callback uses the root qualifier.
     * @return Shared immutable rules after type finalization and syntax validation.
     */
    static std::shared_ptr<const PreparedLanguage> materialize(
        VersionId version, const LanguageDefinition &definition, const QualifyType &qualify);

private:
    LanguageDefinition::Features features_{};
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_LANGUAGEBUILDER_HPP
