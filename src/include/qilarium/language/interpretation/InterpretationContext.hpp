/// @file InterpretationContext.hpp
/// @brief Carries the active revision and execution state for an interpretation.
#pragma once

#include "InterpretationTree.hpp"
#include "../versioning/VersionHistory.hpp"
#include "../definition/PreparedLanguage.hpp"
#include "ProgramState.hpp"

#include <qilarium/engine/execution/RuntimeContext.hpp>

namespace qilarium::language {

/// Carries the active revision and execution state for an interpretation.
class InterpretationContext {
public:
    InterpretationContext(
        std::shared_ptr<VersionHistory> history,
        ProgramState &state,
        std::shared_ptr<const PreparedLanguage> pinned,
        runtime::RuntimeContext &runtime);

    /// Return the selected successor revision.
    VersionId version() const noexcept;
    ProgramState &program() noexcept;

    /// Return the immutable rules currently executing.
    const PreparedLanguage &pinned() const noexcept;
    VersionHistory &history() noexcept;

    /// Return the runtime bound to the pinned registry.
    runtime::RuntimeContext &runtime() noexcept;

    /// Set the next revision without rebinding the current runtime.
    void activate(VersionId version);

private:
    friend class Interpreter;
    VersionId version_{};
    std::shared_ptr<VersionHistory> history_{};
    ProgramState &program_;
    std::shared_ptr<const PreparedLanguage> pinned_{};
    runtime::RuntimeContext &runtime_;
};

} // namespace qilarium::language
