/**
 * @file BuildContext.cpp
 * @brief Keep the controllers at stable addresses while a revision is in use.
 */
#include <qilarium/language/definition/BuildContext.hpp>

namespace qilarium::language {

BuildContext::BuildContext()
    : engine_{controllers::EngineControllerOptions{.preprocessMode = controllers::PreprocessMode::Disabled}},
      atomic_{engine_}, essentials_{engine_}, layouts_{types_}, storage_{types_, layouts_} {}

void BuildContext::bindRole(TypeRole role, std::string name) {
    if (!types_.hasType(name) || !roles_.emplace(role, name).second) {
        throw std::invalid_argument("Invalid or duplicate type role for " + name);
    }
}

const std::string &BuildContext::role(TypeRole role) const {
    auto entry{roles_.find(role)};
    if (entry == roles_.end()) {
        throw std::invalid_argument("Missing language type role");
    }
    return entry->second;
}

void BuildContext::intrinsic(TypeKind kind, std::string spelling, std::string feature) {
    if (kind == TypeKind::Nominal || spelling.empty() || feature.empty() ||
        this->kind(spelling) != TypeKind::Nominal || types_.hasType(spelling) ||
        !intrinsics_.emplace(kind, Intrinsic{spelling, feature}).second) {
        throw std::invalid_argument("Invalid or duplicate intrinsic type " + spelling);
    }
}

TypeKind BuildContext::kind(std::string_view spelling) const {
    for (const auto &[kind, entry] : intrinsics_) {
        if (entry.spelling == spelling) {
            return kind;
        }
    }
    return TypeKind::Nominal;
}

const std::string &BuildContext::spelling(TypeKind kind) const {
    return intrinsics_.at(kind).spelling;
}

const std::string &BuildContext::provider(TypeKind kind) const {
    return intrinsics_.at(kind).provider;
}

bool BuildContext::knowsType(std::string_view name) const {
    auto kind{this->kind(name)};
    if (kind != TypeKind::Nominal) {
        return kind != TypeKind::Null && kind != TypeKind::List;
    }
    return types_.hasType(std::string(name)) || engine_.hasCapability("user.type." + std::string(name));
}

assets::atomic::OperationInfo BuildContext::operation(std::string_view token, bool unary) const {
    using namespace assets::atomic;
    const auto arity{unary ? OperationArity::Unary : OperationArity::Binary};
    for (const auto &op : atomic_.operations()) {
        if (op.arity == arity && op.pattern.token == token) {
            return op;
        }
    }
    OperationInfo info{};
    info.arity = arity;
    info.id = std::string(unary ? "operator.unary." : "operator.") + std::string(token);
    info.pattern = TokenPattern::text(std::string(token));
    return info;
}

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
