/**
 * @file Runtime.cpp
 * @brief Boundary between the host program and the executing tree.
 */
#include "qilarium/engine/execution/Runtime.hpp"

#include <stdexcept>
#include <string>

namespace qilarium::runtime {
namespace {

/**
 * @brief Check that the last handler consumed any outgoing control transfer.
 * @param context Final execution state.
 * @param entry Entry point name for the diagnostic.
 * @throws std::runtime_error If a signal remains pending at the root.
 */
void checkCompletion(const RuntimeContext &context, const char *entry) {
    if (context.hasSignal()) [[unlikely]] {
        throw std::runtime_error(
            std::string{entry} + ": unhandled control signal '" + context.controlSignal().kind.value + "'");
    }
}

} // namespace

/**
 * @details The host receives the value only after the final signal check.
 */
Value Runtime::eval(const ast::Node &root) const {
    RuntimeContext context{registry_};
    Value result{context.eval(root)};
    checkCompletion(context, "Runtime::eval");
    return result;
}

/**
 * @details Automatic context destruction also releases scopes on exceptions.
 */
void Runtime::exec(const ast::Node &root) const {
    RuntimeContext context{registry_};
    context.exec(root);
    checkCompletion(context, "Runtime::exec");
}

} // namespace qilarium::runtime
