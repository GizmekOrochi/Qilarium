/**
 * @file RuntimeContext.hpp
 * @brief État d’une exécution partagé par les gestionnaires de l’AST.
 */
#pragma once

#include "ControlSignal.hpp"
#include "Environment.hpp"
#include "RuntimeRegistry.hpp"

#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>

namespace qilarium::runtime {

/// @brief Déclarations conservées par nom pour la durée du contexte, indépendamment des portées.
using BindingMap = std::unordered_map<std::string, ast::NodePtr>;

/**
 * @brief État mutable d’une exécution ou d’une suite d’évaluations liées.
 *
 * Le registre est emprunté. Le contexte possède ses environnements, les références
 * partagées vers les déclarations et l’éventuel signal en attente. Un contexte
 * est destiné à un seul fil d’exécution, y compris lors du premier accès à env().
 * Créer des contextes distincts permet de séparer les états.
 */
class RuntimeContext {
public:
    /**
     * @brief Ouvre une exécution avec une portée racine logiquement vide.
     * @param registry Registre dont la durée de vie doit couvrir celle du contexte.
     */
    explicit RuntimeContext(const RuntimeRegistry &registry) noexcept : registry_{registry} {}

    /**
     * @brief Empêche l’emprunt d’un registre détruit à la fin de l’expression.
     * @param registry Registre temporaire interdit.
     */
    RuntimeContext(const RuntimeRegistry &&registry) = delete;

    /**
     * @brief Évalue une expression dans ce contexte sans réinitialiser son état.
     * @param node Expression à évaluer.
     * @return Résultat du gestionnaire sélectionné.
     * @throws std::runtime_error Si la catégorie ne possède aucun évaluateur.
     */
    Value eval(const ast::Node &node) {
        return registry_.eval(node, *this);
    }

    /**
     * @brief Exécute une instruction en conservant variables, liaisons et signaux.
     * @param node Instruction à exécuter.
     * @throws std::runtime_error Si aucun gestionnaire d’instruction ne correspond.
     */
    void exec(const ast::Node &node) {
        registry_.exec(node, *this);
    }

    /**
     * @brief Empile une portée vide dont le parent est la portée active.
     * @post Les références aux portées englobantes restent valides.
     */
    void pushScope();

    /**
     * @brief Détruit les variables locales et réactive la portée englobante.
     * @throws std::runtime_error Si seule la racine est active.
     * @warning Les pointeurs vers les variables de la portée retirée deviennent invalides.
     */
    void popScope();

    /**
     * @brief Accède aux variables visibles par le gestionnaire actif.
     * @return Portée modifiable, valide jusqu’à son dépilement ou la destruction du contexte.
     */
    Environment &env() {
        return activeScope();
    }

    /**
     * @brief Consulte les variables de la portée active.
     * @return Référence constante ayant la même durée de validité que celle de env().
     */
    const Environment &env() const {
        return activeScope();
    }

    /**
     * @brief Retrouve la configuration associée à l’exécution.
     * @return Registre emprunté lors de la construction.
     */
    const RuntimeRegistry &registry() const noexcept {
        return registry_;
    }

    /**
     * @brief Crée ou remplace une liaison de déclaration à l’échelle du contexte.
     * @param name Nom de la liaison.
     * @param node Nœud dont le contexte partage la propriété.
     * @throws std::runtime_error Si le nom est vide ou le pointeur nul.
     */
    void bindNode(std::string name, ast::NodePtr node);

    /**
     * @brief Obtient une référence partagée vers la déclaration courante.
     * @param name Nom de la liaison.
     * @return Pointeur partagé, ou @c nullptr si le nom est inconnu.
     */
    ast::NodePtr boundNode(const std::string &name) const;

    /**
     * @brief Teste une liaison sans incrémenter le compteur de références du nœud.
     * @param name Nom de la liaison.
     * @return Vrai si une déclaration est associée à ce nom.
     */
    bool hasBoundNode(const std::string &name) const {
        return nodeBindings_.contains(name);
    }

    /**
     * @brief Dépose un signal que les gestionnaires englobants peuvent consulter.
     * @param value Nature du transfert et résultat éventuel.
     * @throws std::runtime_error Si l’identifiant est vide ou un signal déjà présent.
     * @post Un signal refusé laisse le précédent intact.
     */
    void signal(ControlSignal value);

    /**
     * @brief Consulte l’état de contrôle sans consommer le signal.
     * @return Vrai si une décision reste à traiter.
     */
    bool hasSignal() const noexcept {
        return signal_.has_value();
    }

    /**
     * @brief Teste le type du signal en attente.
     * @param kind Identifiant à comparer exactement.
     * @return Vrai si un signal de ce type est présent.
     */
    bool hasSignal(const ids::ControlSignalKind &kind) const noexcept {
        return signal_ && signal_->kind.value == kind.value;
    }

    /**
     * @brief Consulte le signal sans le retirer.
     * @return Référence valide jusqu’à consommation ou destruction du contexte.
     * @throws std::runtime_error Si aucun signal n’est en attente.
     */
    const ControlSignal &controlSignal() const;

    /**
     * @brief Extrait le signal et libère son emplacement.
     * @return Signal complet, avec sa charge utile.
     * @throws std::runtime_error Si aucun signal n’est en attente.
     */
    ControlSignal takeSignal();

    /**
     * @brief Émet un signal de retour avec sa valeur.
     * @param value Résultat à rendre à l’appelant.
     * @throws std::runtime_error Si un autre transfert est en attente.
     */
    void returnValue(Value value);

    /**
     * @brief Détermine si le signal appartient au mécanisme de retour.
     * @return Vrai si le signal en attente est ReturnSignalKind.
     */
    bool hasReturn() const noexcept {
        return hasSignal(ReturnSignalKind);
    }

    /**
     * @brief Consomme exclusivement un retour et laisse les autres signaux intacts.
     * @return Valeur transférée, ou @c void en l’absence de retour.
     */
    Value takeReturn();

private:
    /**
     * @brief Matérialise la racine au premier accès aux variables.
     * @return Portée active, interne au contexte et exposée en lecture seule par env() const.
     */
    Environment &activeScope() const;

    const RuntimeRegistry &registry_;                   ///< Configuration empruntée, commune aux appels imbriqués.
    mutable std::unique_ptr<Environment> root_{};       ///< Racine stable, même après déplacement du contexte.
    std::unique_ptr<std::deque<Environment>> scopes_{}; ///< Portées imbriquées à adresses stables.
    BindingMap nodeBindings_{};                         ///< Déclarations indépendantes des variables locales.
    std::optional<ControlSignal> signal_{};             ///< Unique transfert en attente de traitement.
};

} // namespace qilarium::runtime
