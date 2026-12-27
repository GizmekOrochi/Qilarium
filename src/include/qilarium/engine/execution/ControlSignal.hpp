/**
 * @file ControlSignal.hpp
 * @brief Transport d’une décision de contrôle entre gestionnaires imbriqués.
 */
#pragma once

#include "../foundation/Ids.hpp"
#include "Value.hpp"

namespace qilarium::runtime {

/**
 * @brief Signal coopératif dont le sens est défini par les gestionnaires du langage.
 *
 * L’émission ne déroule pas la pile C++. Un gestionnaire doit laisser passer
 * les signaux qu’il ne traite pas. Un seul signal peut rester en attente.
 * @see RuntimeContext::signal()
 * @see RuntimeContext::takeSignal()
 */
struct ControlSignal {
    ids::ControlSignalKind kind{""}; ///< Identifiant à renseigner avant émission.
    Value payload{};                 ///< Résultat transporté, ou @c void par défaut.
};

/// @brief Identifiant reconnu par les trois méthodes de retour de RuntimeContext.
inline const ids::ControlSignalKind ReturnSignalKind{"return"};

} // namespace qilarium::runtime
