/**
 * @file Runtime.hpp
 * @brief Interface publique du runtime et lancement d’une exécution isolée.
 *
 * Ce fichier expose les composants du runtime par le chemin d’inclusion historique.
 */
#pragma once

#include "ControlSignal.hpp"
#include "Environment.hpp"
#include "Handlers.hpp"
#include "RuntimeContext.hpp"
#include "RuntimeRegistry.hpp"
#include "Value.hpp"

namespace qilarium::runtime {

/**
 * @brief Lance un arbre avec un contexte neuf à chaque appel.
 *
 * Les configurations du registre subsistent entre appels. Les portées, les
 * liaisons et les signaux appartiennent à chaque exécution. Pour les partager
 * entre plusieurs nœuds, utiliser un même RuntimeContext.
 */
class Runtime {
public:
    /**
     * @brief Associe un registre emprunté aux futures exécutions.
     * @param registry Registre qui doit rester vivant pendant l’utilisation du runtime.
     */
    explicit Runtime(const RuntimeRegistry &registry) noexcept : registry_{registry} {}

    /**
     * @brief Interdit une référence pendante vers un registre temporaire.
     * @param registry Registre temporaire interdit.
     */
    Runtime(const RuntimeRegistry &&registry) = delete;

    /**
     * @brief Évalue une expression racine dans un contexte isolé.
     * @param root Nœud racine de l’expression.
     * @return Valeur indépendante du contexte local détruit à la sortie.
     * @throws std::runtime_error Si le gestionnaire manque ou laisse un signal non traité.
     * @note Les exceptions du gestionnaire sont propagées à l’appelant.
     */
    Value eval(const ast::Node &root) const;

    /**
     * @brief Exécute une instruction racine dans un contexte isolé.
     * @param root Nœud racine de l’instruction.
     * @throws std::runtime_error Si le gestionnaire manque ou laisse un signal non traité.
     * @note Les exceptions du gestionnaire sont propagées à l’appelant.
     */
    void exec(const ast::Node &root) const;

private:
    const RuntimeRegistry &registry_; ///< Configuration empruntée, sans état d’exécution partagé.
};

} // namespace qilarium::runtime
