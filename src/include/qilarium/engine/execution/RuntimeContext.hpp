/**
 * @file RuntimeContext.hpp
 * @brief Execution state shared by AST handlers.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_RUNTIMECONTEXT_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_RUNTIMECONTEXT_HPP

#include "ControlSignal.hpp"
#include "Environment.hpp"
#include "RuntimeRegistry.hpp"

#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>

namespace qilarium::runtime {

/**
 * @brief Declarations retained by name for the lifetime of the context across scopes.
 */
using BindingMap = std::unordered_map<std::string, ast::NodePtr>;

/**
 * @class RuntimeContext
 * @brief Mutable state for one run or a series of related evaluations.
 *
 * The context borrows its registry and owns its environments, shared
 * declaration references and pending signal. Use each context from one
 * thread, including the first call to env(). Separate contexts keep
 * their execution states independent.
 */
class RuntimeContext {
public:
    /**
     * @brief Start a run with a logically empty root scope.
     * @param registry Registry whose lifetime must cover that of the context.
     */
    explicit RuntimeContext(const RuntimeRegistry &registry) noexcept : registry_{registry} {}

    /**
     * @brief Reject borrowing a registry destroyed at the end of the expression.
     * @param registry Temporary registry rejected by this overload.
     */
    RuntimeContext(const RuntimeRegistry &&registry) = delete;

    /**
     * @brief Evaluate an expression while preserving the current state.
     * @param node Expression to evaluate.
     * @return Result from the selected handler.
     * @throws std::runtime_error If no evaluator exists for the node kind.
     */
    Value eval(const ast::Node &node) {
        return registry_.eval(node, *this);
    }

    /**
     * @brief Execute a statement while retaining variables, bindings and signals.
     * @param node Statement to execute.
     * @throws std::runtime_error If there is no matching statement handler.
     */
    void exec(const ast::Node &node) {
        registry_.exec(node, *this);
    }

    /**
     * @brief Push an empty scope whose parent is the active scope.
     * @post References to enclosing scopes remain valid.
     */
    void pushScope();

    /**
     * @brief Destroy locals and restore the enclosing scope.
     * @throws std::runtime_error If only the root scope is active.
     * @warning Pointers into the removed scope become invalid.
     */
    void popScope();

    /**
     * @brief Access variables visible to the active handler.
     * @return Mutable scope valid until popped or until context destruction.
     */
    Environment &env() {
        return activeScope();
    }

    /**
     * @brief Inspect variables in the active scope.
     * @return Const reference with the same lifetime as the result of env().
     */
    const Environment &env() const {
        return activeScope();
    }

    /**
     * @brief Inspect the configuration used by this run.
     * @return Registry borrowed at construction.
     */
    const RuntimeRegistry &registry() const noexcept {
        return registry_;
    }

    /**
     * @brief Create or replace a declaration binding for the entire context.
     * @param name Binding name.
     * @param node Node whose ownership the context shares.
     * @throws std::runtime_error If the name is empty or the pointer is null.
     */
    void bindNode(std::string name, ast::NodePtr node);

    /**
     * @brief Retrieve the current declaration through a shared reference.
     * @param name Binding name.
     * @return Shared pointer, or @c nullptr for an unknown name.
     */
    ast::NodePtr boundNode(const std::string &name) const;

    /**
     * @brief Check a binding without increasing the node reference count.
     * @param name Binding name.
     * @return True if a declaration is associated with this name.
     */
    bool hasBoundNode(const std::string &name) const {
        return nodeBindings_.contains(name);
    }

    /**
     * @brief Store a signal for the enclosing handlers to inspect.
     * @param value Control transfer kind and optional result.
     * @throws std::runtime_error If the ID is empty or a signal is already pending.
     * @post Rejecting a signal leaves the previous signal intact.
     */
    void signal(ControlSignal value);

    /**
     * @brief Inspect control state without consuming its signal.
     * @return True if a control transfer is pending.
     */
    bool hasSignal() const noexcept {
        return signal_.has_value();
    }

    /**
     * @brief Test the pending signal kind.
     * @param kind Exact identifier to match.
     * @return True if a signal of this kind is pending.
     */
    bool hasSignal(const ids::ControlSignalKind &kind) const noexcept {
        return signal_ && signal_->kind.value == kind.value;
    }

    /**
     * @brief Inspect a signal without removing it.
     * @return Reference valid until the signal is consumed or the context is destroyed.
     * @throws std::runtime_error If there is no pending signal.
     */
    const ControlSignal &controlSignal() const;

    /**
     * @brief Extract the signal and clear its slot.
     * @return Complete signal with its payload.
     * @throws std::runtime_error If there is no pending signal.
     */
    ControlSignal takeSignal();

    /**
     * @brief Send a return signal with the supplied value.
     * @param value Result to transfer to the caller.
     * @throws std::runtime_error If another transfer is pending.
     */
    void returnValue(Value value);

    /**
     * @brief Check for a function return signal.
     * @return True when the pending signal has kind ReturnSignalKind.
     */
    bool hasReturn() const noexcept {
        return hasSignal(ReturnSignalKind);
    }

    /**
     * @brief Consume a return while leaving other signals intact.
     * @return Returned value, or @c void if there is no return.
     */
    Value takeReturn();

private:
    /**
     * @brief Create the root on first access to variables.
     * @return Internal active scope, exposed read-only through the const env() overload.
     */
    Environment &activeScope() const;

    const RuntimeRegistry &registry_;                   /**< Borrowed configuration shared by nested calls. */
    mutable std::unique_ptr<Environment> root_{};       /**< Stable root even when the context moves. */
    std::unique_ptr<std::deque<Environment>> scopes_{}; /**< Nested scopes with stable addresses. */
    BindingMap nodeBindings_{};                         /**< Declarations independent of local variables. */
    std::optional<ControlSignal> signal_{};             /**< Single pending control transfer. */
};

} // namespace qilarium::runtime

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_RUNTIMECONTEXT_HPP
