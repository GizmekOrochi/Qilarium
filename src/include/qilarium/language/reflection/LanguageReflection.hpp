/// @file LanguageReflection.hpp
/// @brief Reads historical properties and prepares immutable feature replacements.
#pragma once

#include "../versioning/VersionHistory.hpp"

#include <any>

namespace qilarium::language {

/// Reads historical properties and prepares immutable feature replacements.
class LanguageReflection {
public:
    explicit LanguageReflection(VersionHistory &history);

    /// List descriptor properties in their reflection order.
    std::vector<std::string> get(VersionId version, std::string_view feature) const;

    /// Copy a property from a specific revision.
    std::any get(VersionId version, std::string_view feature, std::string_view property) const;

    /// Validate an edited copy and return the new child revision.
    VersionId set(VersionId version, std::string_view feature, std::string_view property, std::any value);

private:
    VersionHistory &history_;
};

} // namespace qilarium::language
