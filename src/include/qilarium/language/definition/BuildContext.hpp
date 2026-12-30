/**
 * @file BuildContext.hpp
 * @brief Owns the engine and asset controllers in dependency order.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_BUILDCONTEXT_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_BUILDCONTEXT_HPP

#include "../interpretation/StructuralParser.hpp"

#include <map>
#include <qilarium/assets/atomic/AtomicController.hpp>
#include <qilarium/assets/essentials/EssentialsController.hpp>
#include <qilarium/assets/types/TypeController.hpp>
#include <qilarium/assets/types/LayoutController.hpp>
#include <qilarium/assets/types/StorageController.hpp>
#include <qilarium/assets/memory/MemoryController.hpp>

namespace qilarium::language {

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

private:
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
