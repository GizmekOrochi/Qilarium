/**
 * @file RuntimeRegistry.cpp
 * @brief Installation et appel des expressions, instructions et déclarations.
 */
#include "qilarium/engine/execution/RuntimeRegistry.hpp"
#include "qilarium/engine/foundation/registry/RegistryHelpers.hpp"

#include <stdexcept>
#include <string>
#include <utility>

namespace qilarium::runtime {
namespace {

/**
 * @brief Vérifie la contribution puis applique la politique commune des registres du moteur.
 * @tparam Table Table associative d’une seule famille de gestionnaires.
 * @param[in,out] table Destination de l’enregistrement.
 * @param kind Catégorie du nœud.
 * @param handler Gestionnaire transféré si la politique le permet.
 * @param policy Politique des doublons du registre.
 * @param owner Nom de la fonction publique pour le diagnostic.
 * @return Statut d’enregistrement de cette contribution.
 * @throws std::runtime_error Si la contribution est invalide ou le doublon interdit.
 */
template <class Table>
registry::RegisterStatus install(
    Table &table,
    std::string &&kind,
    typename Table::mapped_type &&handler,
    registry::DuplicatePolicy policy,
    const std::string &owner) {
    if (kind.empty()) {
        throw std::runtime_error(owner + ": kind cannot be empty");
    }
    if (!handler) {
        throw std::runtime_error(owner + ": handler cannot be empty");
    }
    return registry::registerEntry(table, std::move(kind), std::move(handler), policy, owner);
}

} // namespace

/// @details Les expressions et le relais binaire se partagent cet espace de noms.
registry::RegisterStatus RuntimeRegistry::expression(std::string kind, ExprHandler handler) {
    static const std::string owner{"RuntimeRegistry::expression"};
    return install(expressions_, std::move(kind), std::move(handler), duplicatePolicy_, owner);
}

/// @details Une instruction peut porter le même nom qu’une expression.
registry::RegisterStatus RuntimeRegistry::statement(std::string kind, StmtHandler handler) {
    static const std::string owner{"RuntimeRegistry::statement"};
    return install(statements_, std::move(kind), std::move(handler), duplicatePolicy_, owner);
}

/// @details Les déclarations sont traitées uniquement sur demande du langage.
registry::RegisterStatus RuntimeRegistry::declaration(std::string kind, DeclHandler handler) {
    static const std::string owner{"RuntimeRegistry::declaration"};
    return install(declarations_, std::move(kind), std::move(handler), duplicatePolicy_, owner);
}

/// @details Le registre invoque directement la fonction stockée, sans copier sa fermeture.
Value RuntimeRegistry::eval(const ast::Node &node, RuntimeContext &context) const {
    const auto &kind{node.kind()};
    const auto it{expressions_.find(kind)};
    if (it == expressions_.end()) [[unlikely]] {
        throw std::runtime_error("RuntimeRegistry::eval: no runtime expression handler for '" + kind + "'");
    }
    return it->second(node, context);
}

/// @details La décision de poursuivre après un signal appartient au gestionnaire appelant.
void RuntimeRegistry::exec(const ast::Node &node, RuntimeContext &context) const {
    const auto &kind{node.kind()};
    const auto it{statements_.find(kind)};
    if (it == statements_.end()) [[unlikely]] {
        throw std::runtime_error("RuntimeRegistry::exec: no runtime statement handler for '" + kind + "'");
    }
    it->second(node, context);
}

/// @details Seuls les deux cas d’absence sont transformés en erreurs par cette variante stricte.
void RuntimeRegistry::declare(const ast::NodePtr &node, RuntimeContext &context) const {
    if (tryDeclare(node, context)) {
        return;
    }
    if (!node) {
        throw std::runtime_error("RuntimeRegistry::declare: node cannot be null");
    }
    throw std::runtime_error("RuntimeRegistry::declare: no runtime declaration handler for '" + node->kind() + "'");
}

/// @details Une liaison éventuelle est créée par le gestionnaire qui reçoit le nœud partagé.
bool RuntimeRegistry::tryDeclare(const ast::NodePtr &node, RuntimeContext &context) const {
    if (!node) {
        return false;
    }
    const auto it{declarations_.find(node->kind())};
    if (it == declarations_.end()) {
        return false;
    }
    it->second(node, context);
    return true;
}

} // namespace qilarium::runtime
