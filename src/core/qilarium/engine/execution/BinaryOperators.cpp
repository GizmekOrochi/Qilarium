/**
 * @file BinaryOperators.cpp
 * @brief Select a binary operation from the textual field on an AST node.
 */
#include "qilarium/engine/execution/RuntimeContext.hpp"
#include "qilarium/engine/execution/RuntimeRegistry.hpp"
#include "qilarium/engine/foundation/registry/RegistryHelpers.hpp"

#include <stdexcept>
#include <string>
#include <utility>

namespace qilarium::runtime {
namespace {

/**
 * @brief Use the active context's registry without capturing the original registry address.
 * @param node Binary expression received by the expression table.
 * @param[in,out] context Execution context, possibly associated with a copy of the registry.
 * @return Value of the selected operation.
 * @throws std::runtime_error If the operation is missing, malformed or unknown.
 */
Value dispatchBinary(const ast::Node &node, RuntimeContext &context) {
    return context.registry().evalBinary(node, context);
}

} // namespace

/**
 * @details The name remains mutable until dispatcher installation succeeds.
 */
void RuntimeRegistry::setBinaryNodeKind(std::string kind) {
    if (kind.empty()) {
        throw std::runtime_error("RuntimeRegistry::setBinaryNodeKind: kind cannot be empty");
    }
    if (binaryDispatcherInstalled_) {
        throw std::runtime_error(
            "RuntimeRegistry::setBinaryNodeKind: cannot change binary node kind "
            "after binary dispatcher installation");
    }
    binaryNodeKind_ = std::move(kind);
}

/**
 * @details The Ignore policy preserves an existing expression handler.
 */
void RuntimeRegistry::ensureBinaryDispatcher() {
    if (binaryDispatcherInstalled_) {
        return;
    }
    registry::registerEntry(
        expressions_,
        binaryNodeKind_,
        ExprHandler{dispatchBinary},
        duplicatePolicy_,
        "RuntimeRegistry::binaryOperator.dispatcher");
    binaryDispatcherInstalled_ = true;
}

/**
 * @details Validate arguments before locking the binary node kind.
 */
registry::RegisterStatus RuntimeRegistry::binaryOperator(std::string op, BinaryHandler handler) {
    if (op.empty()) {
        throw std::runtime_error("RuntimeRegistry::binaryOperator: operator cannot be empty");
    }
    if (!handler) {
        throw std::runtime_error("RuntimeRegistry::binaryOperator: handler cannot be empty");
    }
    ensureBinaryDispatcher();
    static const std::string owner{"RuntimeRegistry::binaryOperator"};
    return registry::registerEntry(binaryOperators_, std::move(op), std::move(handler), duplicatePolicy_, owner);
}

/**
 * @details Borrow the ID from the node even for names exceeding inline string capacity.
 */
Value RuntimeRegistry::evalBinary(const ast::Node &node, RuntimeContext &context) const {
    const auto &op{node.str("op")};
    const auto it{binaryOperators_.find(op)};
    if (it == binaryOperators_.end()) [[unlikely]] {
        throw std::runtime_error("RuntimeRegistry::evalBinary: no runtime binary operator handler for '" + op + "'");
    }
    return it->second(node, context);
}

} // namespace qilarium::runtime
