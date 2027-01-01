/**
 * @file VersionHistory.hpp
 * @brief Retains historical definitions and creates independent child revisions.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_VERSIONING_VERSIONHISTORY_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_VERSIONING_VERSIONHISTORY_HPP

#include "LanguageVersion.hpp"

#include <map>

#include "TypeRevision.hpp"
#include "../definition/PreparedLanguage.hpp"

namespace qilarium::language {

/**
 * @class VersionHistory
 * @brief Retains historical definitions and creates independent child revisions.
 */
class VersionHistory {
public:
    /**
     * @brief Validate V0 immediately and own all later deltas.
     */
    explicit VersionHistory(LanguageDefinition root);

    /**
     * @brief Return the permanent root identifier.
     */
    VersionId root() const noexcept;

    /**
     * @brief Publish a validated child. Failure consumes no identifier.
     *
     * @param[in] parent Published base revision.
     * @param[in] delta Feature additions, replacements and removals to validate.
     * @return Identifier of the newly published child.
     */
    VersionId fork(VersionId parent, LanguageDelta delta);

    /**
     * @brief Merge both parents by last edit per key, including removals.
     *
     * @param[in] left First parent.
     * @param[in] right Second parent.
     * @return Published merge revision retaining change origins.
     */
    VersionId merge(VersionId left, VersionId right);

    /**
     * @brief Return a stable record for an existing revision.
     *
     * @param[in] id Published revision identifier.
     * @return Borrowed record owned by this history.
     * @throws std::out_of_range If id is unknown.
     */
    const LanguageVersion &get(VersionId id) const;

    /**
     * @brief Reconstruct the complete definition by applying deltas.
     */
    LanguageDefinition resolve(VersionId id) const;

    /**
     * @brief Find one descriptor by walking the first-parent chain.
     */
    Feature resolve(VersionId id, std::string_view feature) const;

    /**
     * @brief Return a validated, immutable set of rules, rebuilt lazily after eviction.
     *
     * @param[in] id Revision whose rules are required.
     * @return Shared ownership of immutable rules. Holding this handle keeps the prepared context alive.
     */
    std::shared_ptr<const PreparedLanguage> prepare(VersionId id) const;

    /**
     * @brief Find the most recent direct or transitive change to a type.
     */
    TypeRevision revision(VersionId id, std::string_view feature) const;

    /**
     * @brief Number of published versions, including the root. IDs are contiguous.
     */
    std::size_t size() const noexcept {
        return versions_.size();
    }

private:
    using Stamps = std::map<FeatureId, VersionId, std::less<>>;
    Stamps stamps(VersionId id) const;
    TypeRevision identify(VersionId id, std::string_view name, Stamps dates,
                          const LanguageDefinition *candidate, const std::vector<VersionId> &parents) const;
    VersionId commit(std::vector<VersionId> parents, LanguageDelta delta, Stamps origins);
    // Merges retain the original date of each imported change, even removals.
    std::map<VersionId, Stamps> imports_{};
    mutable std::shared_ptr<const PreparedLanguage> rootRules_{}, latest_{};
    mutable std::map<VersionId, std::weak_ptr<const PreparedLanguage>> cache_{};
    bool publishing_{};
    friend class LanguageReflection;

    struct Edit {
        VersionId parent{};
        std::string feature{}, property{};
        std::any value{};
        VersionId result{};
    };

    std::optional<Edit> lastEdit_{};
    VersionId edit(VersionId parent, std::string key, std::string property, std::any value, Feature feature);
    LanguageDefinition root_;
    std::map<VersionId, LanguageVersion> versions_{};
    VersionId next_{1};
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_VERSIONING_VERSIONHISTORY_HPP
