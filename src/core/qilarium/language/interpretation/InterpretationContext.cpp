/**
 * @file InterpretationContext.cpp
 * @brief Keep the current unit pinned while allowing a new version for its successor.
 */
#include <qilarium/language/interpretation/InterpretationContext.hpp>

#include <internal/qilarium/language/interpretation/SourceRanges.hpp>

namespace qilarium::language {

InterpretationContext::InterpretationContext(
    std::shared_ptr<VersionHistory> history,
    ProgramState &state,
    std::shared_ptr<const PreparedLanguage> pinned,
    runtime::RuntimeContext &runtime)
    : history_{std::move(history)}, program_{state}, pinned_{std::move(pinned)}, runtime_{runtime} {
    if (!history_ || !pinned_ || &runtime.registry() != &pinned_->rules().engine().runtime()) {
        throw std::invalid_argument("Missing or mismatched runtime rules");
    }
    activate(pinned_->version());
}

VersionId InterpretationContext::version() const noexcept {
    return version_;
}

ProgramState &InterpretationContext::program() noexcept {
    return program_;
}

const PreparedLanguage &InterpretationContext::pinned() const noexcept {
    return *pinned_;
}

VersionHistory &InterpretationContext::history() noexcept {
    return *history_;
}

runtime::RuntimeContext &InterpretationContext::runtime() noexcept {
    return runtime_;
}

void InterpretationContext::activate(VersionId id) {
    history_->get(id);
    version_ = id;
}

InterpretationId
InterpretationTree::enter(std::optional<InterpretationId> parent, VersionId id, InterpretationUnit unit) {
    if (parent) {
        get(*parent);
    }
    detail::text(unit);
    records_.emplace(next_, InterpretationRecord{next_, parent, id, id, std::move(unit)});
    return next_++;
}

void InterpretationTree::leave(InterpretationId id, VersionId version) {
    records_.at(id).exitVersion = version;
}

const InterpretationRecord &InterpretationTree::get(InterpretationId id) const {
    return records_.at(id);
}

} // namespace qilarium::language
