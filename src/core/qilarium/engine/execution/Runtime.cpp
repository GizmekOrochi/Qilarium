/**
 * @file Runtime.cpp
 * @brief Gestion de la frontière entre le programme hôte et l’arbre exécuté.
 */
#include "qilarium/engine/execution/Runtime.hpp"

#include <stdexcept>
#include <string>

namespace qilarium::runtime {
namespace {

/**
 * @brief Vérifie que le dernier gestionnaire a traité tout transfert sortant.
 * @param context État final de l’exécution.
 * @param entry Nom du point d’entrée pour le diagnostic.
 * @throws std::runtime_error Si un signal subsiste à la racine.
 */
void checkCompletion(const RuntimeContext &context, const char *entry) {
    if (context.hasSignal()) [[unlikely]] {
        throw std::runtime_error(std::string{entry} + ": unhandled control signal '"
                                 + context.controlSignal().kind.value + "'");
    }
}

} // namespace

/// @details La valeur n’est remise à l’hôte qu’après vérification du signal final.
Value Runtime::eval(const ast::Node &root) const {
    RuntimeContext context{registry_};
    Value result = context.eval(root);
    checkCompletion(context, "Runtime::eval");
    return result;
}

/// @details La destruction automatique du contexte libère aussi les portées en cas d’exception.
void Runtime::exec(const ast::Node &root) const {
    RuntimeContext context{registry_};
    context.exec(root);
    checkCompletion(context, "Runtime::exec");
}

} // namespace qilarium::runtime
