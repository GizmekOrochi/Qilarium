/**
 * @file Interpreter.hpp
 * @brief Orchestrates deferred parsing and execution without defining syntax.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_INTERPRETER_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_INTERPRETER_HPP

#include <iosfwd>

#include "InterpretationContext.hpp"
#include "StructuralParser.hpp"

namespace qilarium::language {

/**
 * @class Interpreter
 * @brief Orchestrates deferred parsing and execution without defining syntax.
 */
class Interpreter {
public:
    /**
     * @brief Create a fresh program at the root of the supplied history.
     *
     * @param[in] history Shared owner of the revisions available to this program.
     * @throws std::invalid_argument If history is null.
     */
    explicit Interpreter(std::shared_ptr<VersionHistory> history);
    ~Interpreter();
    Interpreter(const Interpreter &) = delete;

    /**
     * @brief Select a revision, run the source and preserve globals for later calls.
     *
     * @param[in] source Source identity, display name and program text.
     * @param[in] version Revision to activate before processing the first unit.
     * @return Exported result of execution, including a pending main call or explicit return.
     * @throws std::logic_error On a reentrant run.
     * @throws std::out_of_range If the revision is unknown.
     */
    runtime::Value run(const source::Source &source, VersionId version);

    /**
     * @brief Execute one range against the registry pinned in the supplied context.
     *
     * @param[in] unit Source range to enter.
     * @param[in,out] context Supplies the program and pinned rules. Its active revision is updated on return.
     * @return Exported result of the unit.
     * @throws std::invalid_argument If histories differ or the context revision differs from its pinned revision.
     */
    runtime::Value execute(const InterpretationUnit &unit, InterpretationContext &context);

    /**
     * @brief Continue with the same globals and the last active version.
     *
     * @param[in] source Input to evaluate in the current program.
     * @return Result of run(source, version()).
     */
    runtime::Value run(const source::Source &source);

    /**
     * @brief Return the active revision for the next unit.
     */
    VersionId version() const noexcept;

    /**
     * @brief Switch the active revision, preserving the program state.
     *
     * @param[in] version Published revision of this interpreter's history.
     * @throws std::out_of_range If lookup fails.
     */
    void activate(VersionId version);

    /**
     * @brief Access this interpreter’s own bindings and retained controllers.
     */
    ProgramState &program() noexcept;

    /**
     * @brief The caller owns the stream for the lifetime of the binding.
     *
     * @param[in,out] output Destination for subsequent program output. Keep it alive until rebound or the interpreter is destroyed.
     */
    void setOutput(std::ostream &output) noexcept;

    /**
     * @brief Read input() from the specified stream. The caller retains ownership.
     *
     * @param[in,out] input Source consumed by subsequent input calls. Keep it alive for the duration of the binding.
     */
    void setInput(std::istream &input) noexcept;

    /**
     * @brief Register an in-memory source for import. No implicit file access.
     *
     * @param[in] module Source stored under its canonical id, falling back to its name.
     * @throws std::invalid_argument If the key is empty or already registered.
     */
    void addModule(source::Source module);

    /**
     * @brief Inspect executed source ranges, their nesting and revision transitions.
     *
     * @return Borrowed reference to the trace owned by this interpreter.
     */
    const InterpretationTree &tree() const noexcept;

private:
    class State;
    std::unique_ptr<State> state_{};
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_INTERPRETER_HPP
