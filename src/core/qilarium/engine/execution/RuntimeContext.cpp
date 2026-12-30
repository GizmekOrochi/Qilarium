/**
 * @file RuntimeContext.cpp
 * @brief Scope and AST binding lifetimes.
 */
#include "qilarium/engine/execution/RuntimeContext.hpp"

#include <stdexcept>
#include <utility>

namespace qilarium::runtime {

/**
 * @details An evaluation without variables allocates no scope table.
 */
Environment &RuntimeContext::activeScope() const {
    if (scopes_ && !scopes_->empty()) {
        return scopes_->back();
    }
    if (!root_) {
        root_ = std::make_unique<Environment>();
    }
    return *root_;
}

/**
 * @details Appending to the deque preserves addresses used by parent links.
 */
void RuntimeContext::pushScope() {
    Environment &parent{env()};
    if (!scopes_) {
        scopes_ = std::make_unique<std::deque<Environment>>();
    }
    scopes_->emplace_back(&parent);
}

/**
 * @details The separately stored root cannot be popped.
 */
void RuntimeContext::popScope() {
    if (!scopes_ || scopes_->empty()) {
        throw std::runtime_error("RuntimeContext::popScope: cannot pop root scope");
    }
    scopes_->pop_back();
}

/**
 * @details Both checks precede mutation to protect the existing binding.
 */
void RuntimeContext::bindNode(std::string name, ast::NodePtr node) {
    if (name.empty()) {
        throw std::runtime_error("RuntimeContext::bindNode: name cannot be empty");
    }
    if (!node) {
        throw std::runtime_error("RuntimeContext::bindNode: node cannot be null");
    }
    nodeBindings_.insert_or_assign(std::move(name), std::move(node));
}

/**
 * @details Unsuccessful lookup creates no entry.
 */
ast::NodePtr RuntimeContext::boundNode(const std::string &name) const {
    const auto it{nodeBindings_.find(name)};
    return it == nodeBindings_.end() ? nullptr : it->second;
}

} // namespace qilarium::runtime
