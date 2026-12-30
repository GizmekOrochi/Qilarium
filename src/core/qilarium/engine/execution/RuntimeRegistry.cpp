/**
 * @file RuntimeRegistry.cpp
 * @brief Install and invoke expression, statement and declaration handlers.
 */
#include "qilarium/engine/execution/RuntimeRegistry.hpp"
#include "qilarium/engine/foundation/registry/RegistryHelpers.hpp"

#include <stdexcept>
#include <string>
#include <utility>

namespace qilarium::runtime {
namespace {

/**
 * @brief Validate the contribution and apply the shared engine registry policy.
 * @tparam Table Associative container for a single handler family.
 * @param[in,out] table Destination registry.
 * @param kind Node kind.
 * @param handler Handler to transfer when permitted by the policy.
 * @param policy Registry duplicate policy.
 * @param owner Public function name used in diagnostics.
 * @return Registration status of this contribution.
 * @throws std::runtime_error If the contribution is invalid or a duplicate is prohibited.
 */
template <class Table>
registry::RegisterStatus install(
    Table &table,
    std::string &&kind,
    typename Table::mapped_type &&handler,
    registry::DuplicatePolicy policy,
    const std::string &owner) {
    if (kind.empty()) {
        throw std::runtime_error(owner + ": kind cannot be empty");
    }
    if (!handler) {
        throw std::runtime_error(owner + ": handler cannot be empty");
    }
    return registry::registerEntry(table, std::move(kind), std::move(handler), policy, owner);
}

} // namespace

/**
 * @details Expressions and the binary dispatcher share this namespace.
 */
registry::RegisterStatus RuntimeRegistry::expression(std::string kind, ExprHandler handler) {
    static const std::string owner{"RuntimeRegistry::expression"};
    return install(expressions_, std::move(kind), std::move(handler), duplicatePolicy_, owner);
}

/**
 * @details A statement and an expression may share a name.
 */
registry::RegisterStatus RuntimeRegistry::statement(std::string kind, StmtHandler handler) {
    static const std::string owner{"RuntimeRegistry::statement"};
    return install(statements_, std::move(kind), std::move(handler), duplicatePolicy_, owner);
}

/**
 * @details Declarations run only at the request of the language.
 */
registry::RegisterStatus RuntimeRegistry::declaration(std::string kind, DeclHandler handler) {
    static const std::string owner{"RuntimeRegistry::declaration"};
    return install(declarations_, std::move(kind), std::move(handler), duplicatePolicy_, owner);
}

/**
 * @details The registry calls the stored function directly without copying its closure.
 */
Value RuntimeRegistry::eval(const ast::Node &node, RuntimeContext &context) const {
    const auto &kind{node.kind()};
    const auto it{expressions_.find(kind)};
    if (it == expressions_.end()) [[unlikely]] {
        throw std::runtime_error("RuntimeRegistry::eval: no runtime expression handler for '" + kind + "'");
    }
    return it->second(node, context);
}

/**
 * @details The calling handler decides whether to continue after a signal.
 */
void RuntimeRegistry::exec(const ast::Node &node, RuntimeContext &context) const {
    const auto &kind{node.kind()};
    const auto it{statements_.find(kind)};
    if (it == statements_.end()) [[unlikely]] {
        throw std::runtime_error("RuntimeRegistry::exec: no runtime statement handler for '" + kind + "'");
    }
    it->second(node, context);
}

/**
 * @details This strict variant reports both absence cases as errors.
 */
void RuntimeRegistry::declare(const ast::NodePtr &node, RuntimeContext &context) const {
    if (tryDeclare(node, context)) {
        return;
    }
    if (!node) {
        throw std::runtime_error("RuntimeRegistry::declare: node cannot be null");
    }
    throw std::runtime_error("RuntimeRegistry::declare: no runtime declaration handler for '" + node->kind() + "'");
}

/**
 * @details The handler receiving the shared node can create its binding.
 */
bool RuntimeRegistry::tryDeclare(const ast::NodePtr &node, RuntimeContext &context) const {
    if (!node) {
        return false;
    }
    const auto it{declarations_.find(node->kind())};
    if (it == declarations_.end()) {
        return false;
    }
    it->second(node, context);
    return true;
}

} // namespace qilarium::runtime
