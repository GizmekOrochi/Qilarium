/**
 * @file LanguageReflection.hpp
 * @brief Reads historical properties and prepares immutable feature replacements.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_REFLECTION_LANGUAGEREFLECTION_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_REFLECTION_LANGUAGEREFLECTION_HPP

#include "../versioning/VersionHistory.hpp"

#include <any>

namespace qilarium::language {

/**
 * @class LanguageReflection
 * @brief Reads historical properties and prepares immutable feature replacements.
 */
class LanguageReflection {
public:
    explicit LanguageReflection(VersionHistory &history);

    /**
     * @brief List descriptor properties in their reflection order.
     */
    std::vector<std::string> get(VersionId version, std::string_view feature) const;

    /**
     * @brief Copy a property from a specific revision.
     */
    std::any get(VersionId version, std::string_view feature, std::string_view property) const;

    /**
     * @brief Validate an edited copy and return the new child revision.
     */
    VersionId set(VersionId version, std::string_view feature, std::string_view property, std::any value);

private:
    VersionHistory &history_;
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_REFLECTION_LANGUAGEREFLECTION_HPP
