/// @file ProgramState.hpp
/// @brief Owns live scopes, bindings and allocations independently of rule revisions.
#pragma once

#include <memory>

#include "../versioning/TypeRevision.hpp"

#include <qilarium/engine/execution/Value.hpp>
#include <qilarium/assets/memory/MemoryController.hpp>

namespace qilarium::language {
namespace detail {

class Execution;

} // namespace detail
class PreparedLanguage;

class ProgramState {
public:
    ProgramState();
    ~ProgramState();
    ProgramState(const ProgramState &) = delete;
    ProgramState &operator=(const ProgramState &) = delete;

    /// Create a lexical scope for subsequent declarations.
    void pushScope();

    /// Release locals without permitting removal of the global scope.
    void popScope();

    /// Keep borrowed type and layout controllers alive for this program.
    void retain(std::shared_ptr<const PreparedLanguage> revision);

    /// Lazily allocate one address space controller per program and retained revision.
    assets::memory::MemoryController &memory(std::shared_ptr<const PreparedLanguage> revision);

    /// Inspect a binding without exposing a mutable cell to the host.
    runtime::Value get(std::string_view name) const;

    /// Return a binding’s original type, including its revision.
    TypeRevision typeOf(std::string_view name) const;

    /// Replace a compatible scalar, enforcing constness and storage width.
    void set(std::string_view name, runtime::Value value);

private:
    friend class detail::Execution;
    class State;
    std::unique_ptr<State> state_{};
};

} // namespace qilarium::language
