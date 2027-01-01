/**
 * @file BuildContext.hpp
 * @brief Owns the engine and asset controllers in dependency order.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_BUILDCONTEXT_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_BUILDCONTEXT_HPP

#include "../interpretation/StructuralParser.hpp"
#include "../versioning/TypeRevision.hpp"

#include <map>
#include <qilarium/assets/atomic/AtomicController.hpp>
#include <qilarium/assets/essentials/EssentialsController.hpp>
#include <qilarium/assets/types/TypeController.hpp>
#include <qilarium/assets/types/LayoutController.hpp>
#include <qilarium/assets/types/StorageController.hpp>
#include <qilarium/assets/memory/MemoryController.hpp>

namespace qilarium::language {

/** Roles used for native values and the results of built-in expressions. */
enum class TypeRole { Integer, Real, Truth, Character, Text, Handle, Pointer };

/**
 * @class BuildContext
 * @brief Owns the engine and asset controllers in dependency order.
 */
class BuildContext {
public:
    BuildContext();
    BuildContext(const BuildContext &) = delete;
    BuildContext &operator=(const BuildContext &) = delete;
    controllers::EngineController &engine() noexcept;
    const controllers::EngineController &engine() const noexcept;
    assets::atomic::AtomicController &atomic() noexcept;
    const assets::atomic::AtomicController &atomic() const noexcept;
    assets::essentials::EssentialsController &essentials() noexcept;
    const assets::essentials::EssentialsController &essentials() const noexcept;
    assets::types::TypeController &types() noexcept;
    const assets::types::TypeController &types() const noexcept;
    assets::types::LayoutController &layouts() noexcept;
    const assets::types::LayoutController &layouts() const noexcept;
    assets::types::StorageController &storage() noexcept;
    const assets::types::StorageController &storage() const noexcept;

    /**
     * @brief Structural extensions apply only to the next unit of the active revision.
     */
    StructuralParser &boundaries() noexcept;
    const StructuralParser &boundaries() const noexcept;

    /**
     * @brief Register a spelling and its semantic operation. Reject ambiguous keywords.
     */
    void keyword(std::string spelling, std::string action);
    std::string action(std::string_view spelling) const;

    /** Attach a default role to a registered concrete type, once per snapshot. */
    void bindRole(TypeRole role, std::string name);
    const std::string &role(TypeRole role) const;
    bool isRole(TypeRole role, std::string_view name) const noexcept {
        auto it{roles_.find(role)};
        return it != roles_.end() && it->second == name;
    }
    /** Bind a structural language kind and the feature that supplied it. */
    void intrinsic(TypeKind kind, std::string spelling, std::string feature);
    TypeKind kind(std::string_view spelling) const;
    const std::string &spelling(TypeKind kind) const;
    const std::string &provider(TypeKind kind) const;
    bool knowsType(std::string_view name) const;

    /** Select a compatible default scalar for subsequent literal and result construction. */
    void selectRole(TypeRole role, std::string name);

    /** Use the installed atomic identity, including for host-registered overloads. */
    assets::atomic::OperationInfo operation(std::string_view token, bool unary = false) const;

private:
    struct Intrinsic {
        std::string spelling{}, provider{};
    };
    std::map<TypeKind, Intrinsic> intrinsics_{};
    std::map<TypeRole, std::string> roles_{};
    StructuralParser boundaries_{};
    std::map<std::string, std::string, std::less<>> keywords_{};
    controllers::EngineController engine_{};
    assets::atomic::AtomicController atomic_;
    assets::essentials::EssentialsController essentials_;
    assets::types::TypeController types_{};
    assets::types::LayoutController layouts_;
    assets::types::StorageController storage_;
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_BUILDCONTEXT_HPP
