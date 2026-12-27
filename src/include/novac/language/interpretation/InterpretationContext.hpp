// Carries the active revision and execution state for an interpretation.
#pragma once
#include "InterpretationTree.hpp"
#include "../versioning/VersionHistory.hpp"
#include "../definition/PreparedLanguage.hpp"
#include "ProgramState.hpp"
#include <novac/engine/execution/RuntimeContext.hpp>

namespace novac::language {
/// Carries the active revision and execution state for an interpretation.
class InterpretationContext {
public:
    InterpretationContext(std::shared_ptr<VersionHistory> history, ProgramState& state, std::shared_ptr<const PreparedLanguage> pinned, runtime::RuntimeContext& runtime);
    VersionId version() const noexcept;
    ProgramState& program() noexcept;
    const PreparedLanguage& pinned() const noexcept;
    VersionHistory& history() noexcept;
    runtime::RuntimeContext& runtime() noexcept;
    void activate(VersionId version);
private:
    friend class Interpreter;
    VersionId version_{};
    std::shared_ptr<VersionHistory> history_;
    ProgramState& program_;
    std::shared_ptr<const PreparedLanguage> pinned_;
    runtime::RuntimeContext& runtime_;
};
} // namespace novac::language
