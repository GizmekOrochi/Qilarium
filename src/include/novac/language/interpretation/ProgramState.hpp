// Owns live scopes, bindings and allocations independently of rule revisions.
#pragma once
#include <memory>
namespace novac::language {
class PreparedLanguage;
class ProgramState {
public:
    ProgramState();
    ~ProgramState();
    ProgramState(const ProgramState&) = delete;
    ProgramState& operator=(const ProgramState&) = delete;
    void pushScope();
    void popScope();
    void retain(std::shared_ptr<const PreparedLanguage> revision);
private:
    class State;
    std::unique_ptr<State> state_;
};
}
