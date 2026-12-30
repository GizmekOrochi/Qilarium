/**
 * @file PreparedLanguage.hpp
 * @brief Owns installed rules for a pinned language revision.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_PREPAREDLANGUAGE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_PREPAREDLANGUAGE_HPP

#include "BuildContext.hpp"
#include "../versioning/LanguageVersion.hpp"

namespace qilarium::language {

class PreparedLanguage {
public:
    PreparedLanguage(VersionId version, std::unique_ptr<BuildContext> rules);
    VersionId version() const noexcept;
    const BuildContext &rules() const noexcept;

private:
    VersionId version_{};
    std::shared_ptr<const BuildContext> rules_{};
    friend class VersionHistory;

    PreparedLanguage(VersionId id, const PreparedLanguage &source) : version_{id}, rules_{source.rules_} {}
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_PREPAREDLANGUAGE_HPP
