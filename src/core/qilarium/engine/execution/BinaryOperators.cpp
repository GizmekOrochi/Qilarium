/**
 * @file BinaryOperators.cpp
 * @brief Sélection d’une opération binaire à partir du champ textuel de l’AST.
 */
#include "qilarium/engine/execution/RuntimeContext.hpp"
#include "qilarium/engine/execution/RuntimeRegistry.hpp"
#include "qilarium/engine/foundation/registry/RegistryHelpers.hpp"

#include <stdexcept>
#include <string>
#include <utility>

namespace qilarium::runtime {
namespace {

/**
 * @brief Utilise le registre du contexte actif sans capturer l’adresse du registre initial.
 * @param node Expression binaire reçue par la table des expressions.
 * @param[in,out] context Contexte de l’exécution, éventuellement associé à une copie du registre.
 * @return Valeur de l’opération sélectionnée.
 * @throws std::runtime_error Si l’opération est absente, mal formée ou inconnue.
 */
Value dispatchBinary(const ast::Node &node, RuntimeContext &context) {
    return context.registry().evalBinary(node, context);
}

} // namespace

/// @details Le nom reste modifiable tant que l’installation du relais n’a pas abouti.
void RuntimeRegistry::setBinaryNodeKind(std::string kind) {
    if (kind.empty()) {
        throw std::runtime_error("RuntimeRegistry::setBinaryNodeKind: kind cannot be empty");
    }
    if (binaryDispatcherInstalled_) {
        throw std::runtime_error(
            "RuntimeRegistry::setBinaryNodeKind: cannot change binary node kind "
            "after binary dispatcher installation");
    }
    binaryNodeKind_ = std::move(kind);
}

/// @details La politique Ignore préserve un éventuel gestionnaire d’expression déjà installé.
void RuntimeRegistry::ensureBinaryDispatcher() {
    if (binaryDispatcherInstalled_) {
        return;
    }
    registry::registerEntry(
        expressions_,
        binaryNodeKind_,
        ExprHandler{dispatchBinary},
        duplicatePolicy_,
        "RuntimeRegistry::binaryOperator.dispatcher");
    binaryDispatcherInstalled_ = true;
}

/// @details Les arguments sont validés avant de figer la catégorie des nœuds binaires.
registry::RegisterStatus RuntimeRegistry::binaryOperator(std::string op, BinaryHandler handler) {
    if (op.empty()) {
        throw std::runtime_error("RuntimeRegistry::binaryOperator: operator cannot be empty");
    }
    if (!handler) {
        throw std::runtime_error("RuntimeRegistry::binaryOperator: handler cannot be empty");
    }
    ensureBinaryDispatcher();
    static const std::string owner{"RuntimeRegistry::binaryOperator"};
    return registry::registerEntry(binaryOperators_, std::move(op), std::move(handler), duplicatePolicy_, owner);
}

/// @details L’identifiant est emprunté au nœud, même pour les noms dépassant la capacité locale d’une chaîne.
Value RuntimeRegistry::evalBinary(const ast::Node &node, RuntimeContext &context) const {
    const auto &op{node.str("op")};
    const auto it{binaryOperators_.find(op)};
    if (it == binaryOperators_.end()) [[unlikely]] {
        throw std::runtime_error("RuntimeRegistry::evalBinary: no runtime binary operator handler for '" + op + "'");
    }
    return it->second(node, context);
}

} // namespace qilarium::runtime
