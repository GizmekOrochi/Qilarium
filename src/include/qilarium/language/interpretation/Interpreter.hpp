/// @file Interpreter.hpp
/// @brief Orchestrates deferred parsing and execution without defining syntax.
#pragma once

#include <iosfwd>

#include "InterpretationContext.hpp"
#include "StructuralParser.hpp"

namespace qilarium::language {

/// Orchestrates deferred parsing and execution without defining syntax.
class Interpreter {
public:
    /// Create a fresh program at the root of the supplied history.
    explicit Interpreter(std::shared_ptr<VersionHistory> history);
    ~Interpreter();
    Interpreter(const Interpreter &) = delete;

    /// Select a revision, run the source and preserve globals for later calls.
    runtime::Value run(const source::Source &source, VersionId version);

    /// Execute one range against the registry pinned in the supplied context.
    runtime::Value execute(const InterpretationUnit &unit, InterpretationContext &context);

    /// Continue with the same globals and the last active version.
    runtime::Value run(const source::Source &source);

    /// Return the active revision for the next unit.
    VersionId version() const noexcept;

    /// Switch the active revision, preserving the program state.
    void activate(VersionId version);

    /// Access this interpreter’s own bindings and retained controllers.
    ProgramState &program() noexcept;

    /// The caller owns the stream for the lifetime of the binding.
    void setOutput(std::ostream &output) noexcept;

    /// Read input() from the specified stream. The caller retains ownership.
    void setInput(std::istream &input) noexcept;

    /// Register an in-memory source for import. No implicit file access.
    void addModule(source::Source module);

    /// Inspect executed source ranges, their nesting and revision transitions.
    const InterpretationTree &tree() const noexcept;

private:
    class State;
    std::unique_ptr<State> state_{};
};

} // namespace qilarium::language
