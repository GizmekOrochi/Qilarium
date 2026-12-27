// Retains historical definitions and creates independent child revisions.
#pragma once
#include "LanguageVersion.hpp"
#include <map>

namespace novac::language {
/// Retains historical definitions and creates independent child revisions.
class VersionHistory {
public:
    explicit VersionHistory(LanguageDefinition root);
    VersionId root() const noexcept;
    VersionId fork(VersionId parent, LanguageDelta delta);
    VersionId merge(VersionId left, VersionId right);
    const LanguageVersion& get(VersionId id) const;
    LanguageDefinition resolve(VersionId id) const;
    Feature resolve(VersionId id, std::string_view feature) const;
private:
    LanguageDefinition root_;
    std::map<VersionId, LanguageVersion> versions_;
    VersionId next_{1};
};
} // namespace novac::language
