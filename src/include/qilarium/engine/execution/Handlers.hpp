/**
 * @file Handlers.hpp
 * @brief Contrats des fonctions installées par les extensions du langage.
 */
#pragma once

#include "../syntax/Node.hpp"
#include "Value.hpp"

#include <functional>

namespace qilarium::runtime {

class RuntimeContext;

/**
 * @brief Évalue un nœud emprunté dans le contexte actif et produit sa valeur.
 *
 * Le gestionnaire choisit quels enfants évaluer et dans quel ordre.
 */
using ExprHandler = std::function<Value(const ast::Node &, RuntimeContext &)>;

/// @brief Évalue un opérateur à partir de son nœud complet pour permettre le court-circuit.
using BinaryHandler = std::function<Value(const ast::Node &, RuntimeContext &)>;

/// @brief Exécute une instruction dans le contexte partagé avec son appelant.
using StmtHandler = std::function<void(const ast::Node &, RuntimeContext &)>;

/// @brief Traite une déclaration dont le pointeur partagé peut être conservé par le contexte.
using DeclHandler = std::function<void(const ast::NodePtr &, RuntimeContext &)>;

} // namespace qilarium::runtime
