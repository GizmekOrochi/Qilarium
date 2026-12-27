// Orchestrates deferred parsing and execution without defining syntax.
#pragma once
#include "InterpretationContext.hpp"
#include "StructuralParser.hpp"

namespace novac::language {
/// Orchestrates deferred parsing and execution without defining syntax.
class Interpreter {
public:
    explicit Interpreter(std::shared_ptr<VersionHistory> history);
    ~Interpreter();
    Interpreter(const Interpreter&) = delete;
    runtime::Value run(const source::Source& source, VersionId version);
    runtime::Value execute(const InterpretationUnit& unit, InterpretationContext& context);
    const InterpretationTree& tree() const noexcept;
private:
    class State;
    std::unique_ptr<State> state_;
};
} // namespace novac::language
