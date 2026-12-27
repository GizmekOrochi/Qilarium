// Reads historical properties and prepares immutable feature replacements.
#pragma once
#include "../versioning/VersionHistory.hpp"
#include <any>

namespace novac::language {
/// Reads historical properties and prepares immutable feature replacements.
class LanguageReflection {
public:
    explicit LanguageReflection(VersionHistory& history);
    std::vector<std::string> get(VersionId version, std::string_view feature) const;
    std::any get(VersionId version, std::string_view feature, std::string_view property) const;
    VersionId set(VersionId version, std::string_view feature, std::string_view property, std::any value);
private:
    VersionHistory& history_;
};
} // namespace novac::language
