/**
 * @file Runtime.hpp
 * @brief Public runtime entry points for isolated execution.
 *
 * This header also exposes the runtime components through their original include path.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_RUNTIME_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_RUNTIME_HPP

#include "ControlSignal.hpp"
#include "Environment.hpp"
#include "Handlers.hpp"
#include "RuntimeContext.hpp"
#include "RuntimeRegistry.hpp"
#include "Value.hpp"

namespace qilarium::runtime {

/**
 * @class Runtime
 * @brief Execute a tree in a fresh context on each call.
 *
 * Registry configuration persists between calls. Scopes, bindings and
 * signals belong to the individual run. Reuse a RuntimeContext to share
 * execution state between several nodes.
 */
class Runtime {
public:
    /**
     * @brief Associate a borrowed registry with future runs.
     * @param registry Registry that must outlive the runtime.
     */
    explicit Runtime(const RuntimeRegistry &registry) noexcept : registry_{registry} {}

    /**
     * @brief Prevent a dangling reference to a temporary registry.
     * @param registry Temporary registry rejected by this overload.
     */
    Runtime(const RuntimeRegistry &&registry) = delete;

    /**
     * @brief Evaluate a root expression in an isolated context.
     * @param root Root expression node.
     * @return A value independent of the local context destroyed on exit.
     * @throws std::runtime_error If no handler exists or a signal remains unhandled.
     * @note Exceptions from the handler propagate to the caller.
     */
    Value eval(const ast::Node &root) const;

    /**
     * @brief Execute a root statement in an isolated context.
     * @param root Root statement node.
     * @throws std::runtime_error If no handler exists or a signal remains unhandled.
     * @note Exceptions from the handler propagate to the caller.
     */
    void exec(const ast::Node &root) const;

private:
    const RuntimeRegistry &registry_; /**< Borrowed configuration with no shared execution state. */
};

} // namespace qilarium::runtime

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_RUNTIME_HPP
