/**
 * @file BuildContext.cpp
 * @brief Keep the controllers at stable addresses while a revision is in use.
 */
#include <qilarium/language/definition/BuildContext.hpp>

namespace qilarium::language {

BuildContext::BuildContext()
    : engine_{controllers::EngineControllerOptions{.preprocessMode = controllers::PreprocessMode::Disabled}},
      atomic_{engine_}, essentials_{engine_}, layouts_{types_}, storage_{types_, layouts_} {}

void BuildContext::keyword(std::string spelling, std::string action) {
    if (spelling.empty() || action.empty() || !keywords_.emplace(spelling, std::move(action)).second) {
        throw std::invalid_argument("Invalid or duplicate keyword " + spelling);
    }
    engine_.ensureKeyword(std::move(spelling));
}

std::string BuildContext::action(std::string_view key) const {
    auto it{keywords_.find(key)};
    return it == keywords_.end() ? std::string{} : it->second;
}

controllers::EngineController &BuildContext::engine() noexcept {
    return engine_;
}

const controllers::EngineController &BuildContext::engine() const noexcept {
    return engine_;
}

assets::atomic::AtomicController &BuildContext::atomic() noexcept {
    return atomic_;
}

const assets::atomic::AtomicController &BuildContext::atomic() const noexcept {
    return atomic_;
}

assets::essentials::EssentialsController &BuildContext::essentials() noexcept {
    return essentials_;
}

const assets::essentials::EssentialsController &BuildContext::essentials() const noexcept {
    return essentials_;
}

assets::types::TypeController &BuildContext::types() noexcept {
    return types_;
}

const assets::types::TypeController &BuildContext::types() const noexcept {
    return types_;
}

assets::types::LayoutController &BuildContext::layouts() noexcept {
    return layouts_;
}

const assets::types::LayoutController &BuildContext::layouts() const noexcept {
    return layouts_;
}

assets::types::StorageController &BuildContext::storage() noexcept {
    return storage_;
}

const assets::types::StorageController &BuildContext::storage() const noexcept {
    return storage_;
}

StructuralParser &BuildContext::boundaries() noexcept {
    return boundaries_;
}

const StructuralParser &BuildContext::boundaries() const noexcept {
    return boundaries_;
}

} // namespace qilarium::language
