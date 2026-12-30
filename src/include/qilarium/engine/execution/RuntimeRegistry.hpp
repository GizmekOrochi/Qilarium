/**
 * @file RuntimeRegistry.hpp
 * @brief Register handlers and dispatch AST nodes by kind.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_RUNTIMEREGISTRY_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_RUNTIMEREGISTRY_HPP

#include "../foundation/Ids.hpp"
#include "../foundation/registry/Registry.hpp"
#include "Handlers.hpp"

#include <string>
#include <unordered_map>
#include <utility>

namespace qilarium::runtime {

/**
 * @class RuntimeRegistry
 * @brief Reusable configuration of runtime behavior for a language.
 *
 * Expression, statement and declaration kinds have separate tables.
 * Operators share a configurable expression kind and dispatch through
 * the textual @c op field.
 * Exceptions from handlers propagate to the caller.
 */
class RuntimeRegistry {
public:
    static constexpr const char *DefaultBinaryNodeKind{"binary"}; /**< Default kind when the language supplies no custom spelling. */

    /**
     * @brief Initialize all four tables with no handlers installed.
     * @param duplicatePolicy Duplicate policy, including registration of the binary dispatcher.
     */
    explicit RuntimeRegistry(registry::DuplicatePolicy duplicatePolicy = registry::DuplicatePolicy::Error)
        : duplicatePolicy_{duplicatePolicy} {}

    /**
     * @brief Select the expression kind reserved for binary dispatch.
     * @param kind Nonempty kind returned by ast::Node::kind().
     * @throws std::runtime_error If the name is empty or the dispatcher is already installed.
     */
    void setBinaryNodeKind(std::string kind);

    /**
     * @brief Read the binary expression kind.
     * @return Reference borrowed from the registry.
     */
    const std::string &binaryNodeKind() const noexcept {
        return binaryNodeKind_;
    }

    /**
     * @brief Associate an expression kind with its evaluator.
     * @param kind Node kind.
     * @param handler Callback that produces a value.
     * @return Status indicating insertion, replacement or an ignored duplicate.
     * @throws std::runtime_error If the key or callback is empty or the policy rejects a duplicate.
     */
    registry::RegisterStatus expression(std::string kind, ExprHandler handler);

    /**
     * @brief Register an expression using a typed identifier.
     * @param kind Kind identifier.
     * @param handler Evaluator to transfer.
     * @return Result of registering the handler by name.
     * @throws std::runtime_error If the ID or handler is empty or the policy rejects a duplicate.
     */
    registry::RegisterStatus expression(const ids::NodeKind &kind, ExprHandler handler) {
        return expression(kind.value, std::move(handler));
    }

    /**
     * @brief Associate a statement kind with an action.
     * @param kind Node kind.
     * @param handler Action to run in the active context.
     * @return Registration status in the statement table.
     * @throws std::runtime_error If the key or callback is empty or the policy rejects a duplicate.
     */
    registry::RegisterStatus statement(std::string kind, StmtHandler handler);

    /**
     * @brief Register a statement using a typed identifier.
     * @param kind Kind identifier.
     * @param handler Action to transfer.
     * @return Result of registering the handler by name.
     * @throws std::runtime_error If the ID or handler is empty or the policy rejects a duplicate.
     */
    registry::RegisterStatus statement(const ids::NodeKind &kind, StmtHandler handler) {
        return statement(kind.value, std::move(handler));
    }

    /**
     * @brief Register declaration handling independently of statements.
     * @param kind Kind of the declared node.
     * @param handler Callback accepting shared ownership of the declaration.
     * @return Registration status in the declaration table.
     * @throws std::runtime_error If the key or callback is empty or the policy rejects a duplicate.
     */
    registry::RegisterStatus declaration(std::string kind, DeclHandler handler);

    /**
     * @brief Register a declaration using a typed identifier.
     * @param kind Kind identifier.
     * @param handler Declaration handler to transfer.
     * @return Result of registering the handler by name.
     * @throws std::runtime_error If the ID or handler is empty or the policy rejects a duplicate.
     */
    registry::RegisterStatus declaration(const ids::NodeKind &kind, DeclHandler handler) {
        return declaration(kind.value, std::move(handler));
    }

    /**
     * @brief Install the dispatcher on the first valid call and register the operation.
     * @param op Semantic ID stored in the @c op field.
     * @param handler Action responsible for evaluating the operands.
     * @return Registration status in the operator table.
     * @throws std::runtime_error If the operation or callback is empty or a conflict is disallowed.
     */
    registry::RegisterStatus binaryOperator(std::string op, BinaryHandler handler);

    /**
     * @brief Register an operation using a typed identifier.
     * @param op Operation identifier.
     * @param handler Binary evaluator to transfer.
     * @return Result of registering the handler by name.
     * @throws std::runtime_error If the ID or handler is empty or a conflict is disallowed.
     */
    registry::RegisterStatus binaryOperator(const ids::Operation &op, BinaryHandler handler) {
        return binaryOperator(op.value, std::move(handler));
    }

    /**
     * @brief Select an operator directly from the @c op field.
     * @param node Expression containing a textual operation identifier.
     * @param[in,out] context State shared with nested evaluations.
     * @throws std::runtime_error If the field is missing, has the wrong type or names an unknown operator.
     */
    Value evalBinary(const ast::Node &node, RuntimeContext &context) const;

    /**
     * @brief Find and invoke the evaluator for the given node kind.
     * @param node Expression borrowed for this call.
     * @param[in,out] context State of this run.
     * @return Evaluator result.
     * @throws std::runtime_error If no evaluator exists for the node kind.
     */
    Value eval(const ast::Node &node, RuntimeContext &context) const;

    /**
     * @brief Execute a statement according to its node kind.
     * @param node Statement borrowed for this call.
     * @param[in,out] context State of this run.
     * @throws std::runtime_error If there is no matching statement handler.
     */
    void exec(const ast::Node &node, RuntimeContext &context) const;

    /**
     * @brief Require a matching declaration handler.
     * @param node Shared pointer to the declaration.
     * @param[in,out] context State receiving any new bindings.
     * @throws std::runtime_error If the node is null or its kind is unknown.
     */
    void declare(const ast::NodePtr &node, RuntimeContext &context) const;

    /**
     * @brief Handle a recognized declaration and propagate handler exceptions.
     * @param node Possibly null shared pointer.
     * @param[in,out] context State receiving any new bindings.
     * @return True on a successful call, false for a null or unrecognized node.
     */
    bool tryDeclare(const ast::NodePtr &node, RuntimeContext &context) const;

private:
    /**
     * @brief Install the dispatcher for the current context's registry once.
     * @throws std::runtime_error If the policy prohibits a previously registered kind.
     */
    void ensureBinaryDispatcher();

    std::unordered_map<std::string, ExprHandler> expressions_{};       /**< Evaluators by node kind. */
    std::unordered_map<std::string, StmtHandler> statements_{};        /**< Statements by node kind. */
    std::unordered_map<std::string, DeclHandler> declarations_{};      /**< Declarations by node kind. */
    std::unordered_map<std::string, BinaryHandler> binaryOperators_{}; /**< Operators by identifier. */
    std::string binaryNodeKind_{DefaultBinaryNodeKind};                /**< Kind shared by the binary dispatcher. */
    bool binaryDispatcherInstalled_{};                                 /**< Locks the kind after dispatcher installation. */
    registry::DuplicatePolicy duplicatePolicy_{};                      /**< Policy shared by all four tables. */
};

} // namespace qilarium::runtime

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_RUNTIMEREGISTRY_HPP
