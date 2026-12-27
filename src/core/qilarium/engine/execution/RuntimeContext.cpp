/**
 * @file RuntimeContext.cpp
 * @brief Durée de vie des portées et des liaisons vers l’AST.
 */
#include "qilarium/engine/execution/RuntimeContext.hpp"

#include <stdexcept>
#include <utility>

namespace qilarium::runtime {

/// @details Une évaluation sans variables ne construit aucune table de portée.
Environment &RuntimeContext::activeScope() const {
    if (scopes_ && !scopes_->empty()) {
        return scopes_->back();
    }
    if (!root_) {
        root_ = std::make_unique<Environment>();
    }
    return *root_;
}

/// @details L’insertion en fin de deque préserve les adresses utilisées par les liens parents.
void RuntimeContext::pushScope() {
    Environment &parent = env();
    if (!scopes_) {
        scopes_ = std::make_unique<std::deque<Environment>>();
    }
    scopes_->emplace_back(&parent);
}

/// @details La racine est stockée séparément et ne peut donc jamais être dépilée.
void RuntimeContext::popScope() {
    if (!scopes_ || scopes_->empty()) {
        throw std::runtime_error("RuntimeContext::popScope: cannot pop root scope");
    }
    scopes_->pop_back();
}

/// @details Les deux validations précèdent la mutation pour protéger la liaison existante.
void RuntimeContext::bindNode(std::string name, ast::NodePtr node) {
    if (name.empty()) {
        throw std::runtime_error("RuntimeContext::bindNode: name cannot be empty");
    }
    if (!node) {
        throw std::runtime_error("RuntimeContext::bindNode: node cannot be null");
    }
    nodeBindings_.insert_or_assign(std::move(name), std::move(node));
}

/// @details Une recherche infructueuse ne crée aucune entrée.
ast::NodePtr RuntimeContext::boundNode(const std::string &name) const {
    const auto it = nodeBindings_.find(name);
    return it == nodeBindings_.end() ? nullptr : it->second;
}

} // namespace qilarium::runtime
