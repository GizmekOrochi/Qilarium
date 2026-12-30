/**
 * @file Handlers.hpp
 * @brief Callback contracts for installed language extensions.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_HANDLERS_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_HANDLERS_HPP

#include "../syntax/Node.hpp"
#include "Value.hpp"

#include <functional>

namespace qilarium::runtime {

class RuntimeContext;

/**
 * @brief Evaluate a borrowed node in the active context and produce its value.
 *
 * The handler decides which children to evaluate and in which order.
 */
using ExprHandler = std::function<Value(const ast::Node &, RuntimeContext &)>;

/**
 * @brief Receive the entire operator node to support short-circuit evaluation.
 */
using BinaryHandler = std::function<Value(const ast::Node &, RuntimeContext &)>;

/**
 * @brief Execute a statement in the caller's context.
 */
using StmtHandler = std::function<void(const ast::Node &, RuntimeContext &)>;

/**
 * @brief Handle a declaration whose shared pointer the context may retain.
 */
using DeclHandler = std::function<void(const ast::NodePtr &, RuntimeContext &)>;

} // namespace qilarium::runtime

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_HANDLERS_HPP
