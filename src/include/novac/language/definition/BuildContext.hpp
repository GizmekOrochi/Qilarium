// Owns the engine and asset controllers in dependency order.
#pragma once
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
    assets::atomic::AtomicController& atomic() noexcept;
    assets::essentials::EssentialsController& essentials() noexcept;
    assets::types::TypeController& types() noexcept;
    assets::types::LayoutController& layouts() noexcept;
    assets::types::StorageController& storage() noexcept;

private:
    controllers::EngineController engine_;
    assets::atomic::AtomicController atomic_;
    assets::essentials::EssentialsController essentials_;
    assets::types::TypeController types_;
    assets::types::LayoutController layouts_;
    assets::types::StorageController storage_;

};
} // namespace novac::language
