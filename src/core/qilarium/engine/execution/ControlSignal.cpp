/**
 * @file ControlSignal.cpp
 * @brief Émission, consultation et consommation des signaux du contexte.
 */
#include "qilarium/engine/execution/RuntimeContext.hpp"

#include <stdexcept>
#include <utility>

namespace qilarium::runtime {

namespace {

/**
 * @brief Valide un transfert avant d’écrire dans l’unique emplacement du contexte.
 * @param context Contexte à consulter sans modifier le signal en attente.
 * @param kind Identifiant du signal demandé.
 * @throws std::runtime_error Si le nom est vide ou un signal déjà présent.
 */
void checkSignal(const RuntimeContext &context, const ids::ControlSignalKind &kind) {
    if (kind.value.empty()) [[unlikely]] {
        throw std::runtime_error("RuntimeContext::signal: signal kind cannot be empty");
    }
    if (context.hasSignal()) [[unlikely]] {
        throw std::runtime_error("RuntimeContext::signal: cannot raise '" + kind.value
                                 + "' while control signal '" + context.controlSignal().kind.value + "' is pending");
    }
}

} // namespace

/// @details Le premier transfert reste prioritaire tant que personne ne l’a consommé.
void RuntimeContext::signal(ControlSignal value) {
    checkSignal(*this, value.kind);
    signal_.emplace(std::move(value));
}

/// @details La référence renvoyée évite de copier une charge utile potentiellement volumineuse.
const ControlSignal &RuntimeContext::controlSignal() const {
    if (!signal_) {
        throw std::runtime_error("RuntimeContext::controlSignal: no control-flow signal is pending");
    }
    return *signal_;
}

/// @details Déplace la charge utile avant la destruction du signal dans le contexte.
ControlSignal RuntimeContext::takeSignal() {
    if (!signal_) {
        throw std::runtime_error("RuntimeContext::takeSignal: no control-flow signal is pending");
    }
    ControlSignal result = std::move(*signal_);
    signal_.reset();
    return result;
}

/// @details Le retour est construit sur place après les contrôles communs aux signaux des extensions.
void RuntimeContext::returnValue(Value value) {
    checkSignal(*this, ReturnSignalKind);
    signal_.emplace(ReturnSignalKind, std::move(value));
}

/// @details Seule la charge utile est déplacée lorsque le type du signal est déjà connu.
Value RuntimeContext::takeReturn() {
    if (!hasReturn()) {
        return Value::voidValue();
    }
    Value result = std::move(signal_->payload);
    signal_.reset();
    return result;
}

} // namespace qilarium::runtime
