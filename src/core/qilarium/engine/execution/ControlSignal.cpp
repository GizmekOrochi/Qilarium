/**
 * @file ControlSignal.cpp
 * @brief Send, inspect and consume control signals in a context.
 */
#include "qilarium/engine/execution/RuntimeContext.hpp"

#include <stdexcept>
#include <utility>

namespace qilarium::runtime {

namespace {

/**
 * @brief Validate the transfer before filling the unique signal slot.
 * @param context Context to inspect without consuming its pending signal.
 * @param kind Signal identifier to check.
 * @throws std::runtime_error If the name is empty or a signal is already pending.
 */
void checkSignal(const RuntimeContext &context, const ids::ControlSignalKind &kind) {
    if (kind.value.empty()) [[unlikely]] {
        throw std::runtime_error("RuntimeContext::signal: signal kind cannot be empty");
    }
    if (context.hasSignal()) [[unlikely]] {
        throw std::runtime_error(
            "RuntimeContext::signal: cannot raise '" + kind.value + "' while control signal '" +
            context.controlSignal().kind.value + "' is pending");
    }
}

} // namespace

/**
 * @details The first transfer retains priority until consumed.
 */
void RuntimeContext::signal(ControlSignal value) {
    checkSignal(*this, value.kind);
    signal_.emplace(std::move(value));
}

/**
 * @details The reference avoids copying a potentially large payload.
 */
const ControlSignal &RuntimeContext::controlSignal() const {
    if (!signal_) {
        throw std::runtime_error("RuntimeContext::controlSignal: no control-flow signal is pending");
    }
    return *signal_;
}

/**
 * @details Move the payload before destroying the signal in the context.
 */
ControlSignal RuntimeContext::takeSignal() {
    if (!signal_) {
        throw std::runtime_error("RuntimeContext::takeSignal: no control-flow signal is pending");
    }
    ControlSignal result{std::move(*signal_)};
    signal_.reset();
    return result;
}

/**
 * @details Construct the return in place after the common extension signal checks.
 */
void RuntimeContext::returnValue(Value value) {
    checkSignal(*this, ReturnSignalKind);
    signal_.emplace(ReturnSignalKind, std::move(value));
}

/**
 * @details Move only the payload when the signal kind is known.
 */
Value RuntimeContext::takeReturn() {
    if (!hasReturn()) {
        return Value::voidValue();
    }
    Value result{std::move(signal_->payload)};
    signal_.reset();
    return result;
}

} // namespace qilarium::runtime
