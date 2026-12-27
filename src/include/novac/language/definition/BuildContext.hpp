/// @file BuildContext.hpp
/// @brief Owns the engine and asset controllers in dependency order.
#pragma once
#include "../interpretation/StructuralParser.hpp"
#include <map>
#include <novac/assets/atomic/AtomicController.hpp>
#include <novac/assets/essentials/EssentialsController.hpp>
#include <novac/assets/types/TypeController.hpp>
#include <novac/assets/types/LayoutController.hpp>
#include <novac/assets/types/StorageController.hpp>
#include <novac/assets/memory/MemoryController.hpp>

namespace novac::language {
/// Owns the engine and asset controllers in dependency order.
class BuildContext {
public:
    BuildContext();
    BuildContext(const BuildContext&) = delete;
    BuildContext& operator=(const BuildContext&) = delete;
    controllers::EngineController& engine() noexcept;
    const controllers::EngineController& engine() const noexcept;
    assets::atomic::AtomicController& atomic() noexcept;
    const assets::atomic::AtomicController& atomic() const noexcept;
    assets::essentials::EssentialsController& essentials() noexcept;
    const assets::essentials::EssentialsController& essentials() const noexcept;
    assets::types::TypeController& types() noexcept;
    const assets::types::TypeController& types() const noexcept;
    assets::types::LayoutController& layouts() noexcept;
    const assets::types::LayoutController& layouts() const noexcept;
    assets::types::StorageController& storage() noexcept;
    const assets::types::StorageController& storage() const noexcept;

    /// Structural extensions apply only to the next unit of the active revision.
    StructuralParser& boundaries() noexcept;
    const StructuralParser& boundaries() const noexcept;
    /// Register a spelling and its semantic operation. Reject ambiguous keywords.
    void keyword(std::string spelling, std::string action);
    std::string action(std::string_view spelling) const;
private:
    StructuralParser boundaries_;
    std::map<std::string,std::string,std::less<>> keywords_;
    controllers::EngineController engine_;
    assets::atomic::AtomicController atomic_;
    assets::essentials::EssentialsController essentials_;
    assets::types::TypeController types_;
    assets::types::LayoutController layouts_;
    assets::types::StorageController storage_;

};
} // namespace novac::language
