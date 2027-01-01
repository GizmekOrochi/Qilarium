/**
 * @file TypeRevision.hpp
 * @brief Identifies a type definition independently of its short name.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_VERSIONING_TYPEREVISION_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_VERSIONING_TYPEREVISION_HPP

#include "LanguageVersion.hpp"

#include <compare>

namespace qilarium::language {

/** Structural kind is independent of the spelling chosen by the language. */
enum class TypeKind { Nominal, Pointer, Array, Void, Inferred, Function, List, Null };

/**
 * @struct TypeRevision
 * @brief Identity retained by a value after its language changes.
 */
struct TypeRevision {
    VersionId introducedIn{}; /**< Revision introducing this combination of type and dependencies. */
    FeatureId definition{}; /**< Feature that supplies the storage and representation. */
    std::string name{}; /**< Normalized type spelling used in diagnostics. */
    TypeKind kind{TypeKind::Nominal};
    auto operator<=>(const TypeRevision &) const = default;
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_VERSIONING_TYPEREVISION_HPP
