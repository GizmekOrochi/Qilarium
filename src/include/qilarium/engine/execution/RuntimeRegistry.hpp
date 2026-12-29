/**
 * @file RuntimeRegistry.hpp
 * @brief Enregistrement et sélection des gestionnaires de nœuds de l’AST.
 */
#pragma once

#include "../foundation/Ids.hpp"
#include "../foundation/registry/Registry.hpp"
#include "Handlers.hpp"

#include <string>
#include <unordered_map>
#include <utility>

namespace qilarium::runtime {

/**
 * @brief Configuration réutilisable des comportements d’exécution d’un langage.
 *
 * Les catégories d’expressions, d’instructions et de déclarations occupent
 * des tables indépendantes. Les opérateurs partagent une catégorie d’expression
 * configurable et sont ensuite sélectionnés par le champ textuel @c op.
 * Les exceptions des gestionnaires remontent à l’appelant sans interception.
 */
class RuntimeRegistry {
public:
    /// @brief Catégorie utilisée si le langage ne fournit pas son propre nom.
    static constexpr const char *DefaultBinaryNodeKind{"binary"};

    /**
     * @brief Initialise les quatre tables sans installer de comportement.
     * @param duplicatePolicy Traitement des doublons, y compris pour le relais binaire.
     */
    explicit RuntimeRegistry(registry::DuplicatePolicy duplicatePolicy = registry::DuplicatePolicy::Error)
        : duplicatePolicy_{duplicatePolicy} {}

    /**
     * @brief Choisit la catégorie réservée au relais des opérations binaires.
     * @param kind Catégorie non vide lue par ast::Node::kind().
     * @throws std::runtime_error Si le nom est vide ou si le relais est déjà installé.
     */
    void setBinaryNodeKind(std::string kind);

    /**
     * @brief Consulte la catégorie des expressions binaires.
     * @return Référence empruntée au registre.
     */
    const std::string &binaryNodeKind() const noexcept {
        return binaryNodeKind_;
    }

    /**
     * @brief Associe une catégorie d’expression à son évaluateur.
     * @param kind Catégorie du nœud.
     * @param handler Fonction produisant une valeur.
     * @return Statut d’insertion, de remplacement ou d’ignorance du doublon.
     * @throws std::runtime_error Pour une clé ou une fonction vide, ou un doublon interdit.
     */
    registry::RegisterStatus expression(std::string kind, ExprHandler handler);

    /**
     * @brief Enregistre une expression avec un identifiant typé.
     * @param kind Identifiant de catégorie.
     * @param handler Évaluateur à transférer.
     * @return Statut de l’enregistrement par nom.
     * @throws std::runtime_error Pour un identifiant ou un gestionnaire vide, ou un doublon interdit.
     */
    registry::RegisterStatus expression(const ids::NodeKind &kind, ExprHandler handler) {
        return expression(kind.value, std::move(handler));
    }

    /**
     * @brief Associe une catégorie d’instruction à une action.
     * @param kind Catégorie du nœud.
     * @param handler Action à exécuter dans le contexte actif.
     * @return Statut de l’enregistrement dans la table des instructions.
     * @throws std::runtime_error Pour une clé ou une fonction vide, ou un doublon interdit.
     */
    registry::RegisterStatus statement(std::string kind, StmtHandler handler);

    /**
     * @brief Enregistre une instruction avec un identifiant typé.
     * @param kind Identifiant de catégorie.
     * @param handler Action à transférer.
     * @return Statut de l’enregistrement par nom.
     * @throws std::runtime_error Pour un identifiant ou un gestionnaire vide, ou un doublon interdit.
     */
    registry::RegisterStatus statement(const ids::NodeKind &kind, StmtHandler handler) {
        return statement(kind.value, std::move(handler));
    }

    /**
     * @brief Enregistre le traitement d’une déclaration indépendamment des instructions.
     * @param kind Catégorie du nœud déclaré.
     * @param handler Fonction recevant le pointeur partagé de la déclaration.
     * @return Statut de l’enregistrement dans la table des déclarations.
     * @throws std::runtime_error Pour une clé ou une fonction vide, ou un doublon interdit.
     */
    registry::RegisterStatus declaration(std::string kind, DeclHandler handler);

    /**
     * @brief Enregistre une déclaration avec un identifiant typé.
     * @param kind Identifiant de catégorie.
     * @param handler Gestionnaire de déclaration à transférer.
     * @return Statut de l’enregistrement par nom.
     * @throws std::runtime_error Pour un identifiant ou un gestionnaire vide, ou un doublon interdit.
     */
    registry::RegisterStatus declaration(const ids::NodeKind &kind, DeclHandler handler) {
        return declaration(kind.value, std::move(handler));
    }

    /**
     * @brief Installe le relais binaire au premier appel valide et enregistre l’opérateur.
     * @param op Identifiant sémantique du champ @c op.
     * @param handler Action responsable de l’évaluation des opérandes.
     * @return Statut de l’opérateur dans sa propre table.
     * @throws std::runtime_error Pour un opérateur ou une fonction vide, ou un conflit interdit.
     */
    registry::RegisterStatus binaryOperator(std::string op, BinaryHandler handler);

    /**
     * @brief Enregistre un opérateur avec un identifiant typé.
     * @param op Identifiant de l’opération.
     * @param handler Évaluateur binaire à transférer.
     * @return Statut de l’enregistrement par nom.
     * @throws std::runtime_error Pour un identifiant ou un gestionnaire vide, ou un conflit interdit.
     */
    registry::RegisterStatus binaryOperator(const ids::Operation &op, BinaryHandler handler) {
        return binaryOperator(op.value, std::move(handler));
    }

    /**
     * @brief Sélectionne directement un opérateur d’après le champ @c op.
     * @param node Expression portant un identifiant d’opération textuel.
     * @param[in,out] context État partagé avec les évaluations imbriquées.
     * @return Valeur produite par l’opérateur.
     * @throws std::runtime_error Si le champ manque, est mal typé ou désigne un opérateur inconnu.
     */
    Value evalBinary(const ast::Node &node, RuntimeContext &context) const;

    /**
     * @brief Recherche et invoque l’évaluateur de la catégorie du nœud.
     * @param node Expression empruntée pendant l’appel.
     * @param[in,out] context État de cette exécution.
     * @return Résultat de l’évaluateur.
     * @throws std::runtime_error Si la catégorie ne possède aucun évaluateur.
     */
    Value eval(const ast::Node &node, RuntimeContext &context) const;

    /**
     * @brief Exécute l’instruction de la catégorie indiquée par le nœud.
     * @param node Instruction empruntée pendant l’appel.
     * @param[in,out] context État de cette exécution.
     * @throws std::runtime_error Si aucun gestionnaire d’instruction ne correspond.
     */
    void exec(const ast::Node &node, RuntimeContext &context) const;

    /**
     * @brief Exige le traitement de la déclaration.
     * @param node Pointeur partagé vers la déclaration.
     * @param[in,out] context État recevant les éventuelles liaisons.
     * @throws std::runtime_error Si le nœud est nul ou sa catégorie inconnue.
     */
    void declare(const ast::NodePtr &node, RuntimeContext &context) const;

    /**
     * @brief Traite une déclaration reconnue et propage les exceptions de son gestionnaire.
     * @param node Pointeur partagé éventuellement nul.
     * @param[in,out] context État recevant les éventuelles liaisons.
     * @return Vrai après un appel réussi, faux pour un nœud nul ou sans gestionnaire.
     */
    bool tryDeclare(const ast::NodePtr &node, RuntimeContext &context) const;

private:
    /**
     * @brief Installe une seule fois le relais vers le registre du contexte actif.
     * @throws std::runtime_error Si la politique interdit une catégorie déjà enregistrée.
     */
    void ensureBinaryDispatcher();

    std::unordered_map<std::string, ExprHandler> expressions_{};       ///< Évaluateurs par catégorie.
    std::unordered_map<std::string, StmtHandler> statements_{};        ///< Instructions par catégorie.
    std::unordered_map<std::string, DeclHandler> declarations_{};      ///< Déclarations par catégorie.
    std::unordered_map<std::string, BinaryHandler> binaryOperators_{}; ///< Opérateurs par identifiant.
    std::string binaryNodeKind_{DefaultBinaryNodeKind};                ///< Catégorie du relais commun.
    bool binaryDispatcherInstalled_{};                                 ///< Verrou du nom après installation du relais.
    registry::DuplicatePolicy duplicatePolicy_{};                      ///< Stratégie commune aux quatre tables.
};

} // namespace qilarium::runtime
