/**
 * @file RuntimeTestSupport.hpp
 * @brief Vérification commune des exceptions contractuelles du runtime.
 */
#pragma once

#include "tester.hpp"

#include <stdexcept>
#include <string_view>
#include <utility>

namespace qilarium::runtime::test {

/**
 * @brief Exécute une action et reconnaît exclusivement les erreurs du runtime.
 * @tparam Action Fonction invocable sans argument.
 * @param action Opération testée.
 * @param expected Diagnostic exact à comparer, vide pour vérifier uniquement le type.
 * @return Vrai si une erreur du type et du texte attendus a été interceptée.
 * @note Les autres exceptions, y compris les échecs du test, remontent au lanceur.
 */
template <class Action>
bool throwsRuntimeError(Action &&action, std::string_view expected = {}) {
    try {
        std::forward<Action>(action)();
    } catch (const std::runtime_error &error) {
        return expected.empty() || expected == error.what();
    }
    return false;
}

} // namespace qilarium::runtime::test
