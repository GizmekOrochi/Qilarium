/**
 * @file ControlSignal.hpp
 * @brief Carry control decisions between nested handlers.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_CONTROLSIGNAL_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_CONTROLSIGNAL_HPP

#include "../foundation/Ids.hpp"
#include "Value.hpp"

namespace qilarium::runtime {

/**
 * @struct ControlSignal
 * @brief Cooperative control signal whose meaning is defined by the language.
 *
 * Sending a signal leaves the C++ stack intact. A handler must propagate
 * any signal it does not handle. Only one signal can be pending.
 * @see RuntimeContext::signal()
 * @see RuntimeContext::takeSignal()
 */
struct ControlSignal {
    ids::ControlSignalKind kind{""}; /**< Identifier required before dispatch. */
    Value payload{};                 /**< Result carried by the signal, or @c void by default. */
};

/**
 * @brief Identifier recognized by the three RuntimeContext return helpers.
 */
inline const ids::ControlSignalKind ReturnSignalKind{"return"};

} // namespace qilarium::runtime

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_CONTROLSIGNAL_HPP
