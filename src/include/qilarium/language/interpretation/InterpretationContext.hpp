/**
 * @file InterpretationContext.hpp
 * @brief Carries the active revision and execution state for an interpretation.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_INTERPRETATIONCONTEXT_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_INTERPRETATIONCONTEXT_HPP

#include "InterpretationTree.hpp"
#include "../versioning/VersionHistory.hpp"
#include "../definition/PreparedLanguage.hpp"
#include "ProgramState.hpp"

#include <qilarium/engine/execution/RuntimeContext.hpp>

namespace qilarium::language {

/**
 * @class InterpretationContext
 * @brief Carries the active revision and execution state for an interpretation.
 */
class InterpretationContext {
public:
    /**
     * @brief Bind a program and a runtime to the prepared revision used by one unit.
     *
     * @param[in] history Shared owner of the revisions available for activation.
     * @param[in,out] state Program whose globals and scopes are used during execution.
     * @param[in] pinned Rules retained for the entire execution of this unit.
     * @param[in,out] runtime Context borrowing the runtime registry in the pinned rules.
     * @throws std::invalid_argument If either owner is missing or the registry differs.
     * @note The borrowed program and runtime must outlive the context.
     */
    InterpretationContext(
        std::shared_ptr<VersionHistory> history,
        ProgramState &state,
        std::shared_ptr<const PreparedLanguage> pinned,
        runtime::RuntimeContext &runtime);

    /**
     * @brief Return the selected successor revision.
     */
    VersionId version() const noexcept;
    ProgramState &program() noexcept;

    /**
     * @brief Return the immutable rules currently executing.
     */
    const PreparedLanguage &pinned() const noexcept;
    VersionHistory &history() noexcept;

    /**
     * @brief Return the runtime bound to the pinned registry.
     */
    runtime::RuntimeContext &runtime() noexcept;

    /**
     * @brief Set the next revision without rebinding the current runtime.
     */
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

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_INTERPRETATIONCONTEXT_HPP
