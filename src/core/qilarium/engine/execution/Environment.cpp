/**
 * @file Environment.cpp
 * @brief Déclaration, affectation et résolution itérative des variables.
 */
#include "qilarium/engine/execution/Environment.hpp"

#include <stdexcept>
#include <type_traits>
#include <utility>

namespace qilarium::runtime {

/// @details try_emplace évite de construire un élément de table en cas de doublon.
bool Environment::define(std::string name, Value value) {
    if (name.empty()) {
        throw std::runtime_error("Environment::define: name cannot be empty");
    }
    return values_.try_emplace(std::move(name), std::move(value)).second;
}

/// @details L’affectation conserve l’adresse de la variable, y compris chez un parent.
bool Environment::assign(const std::string &name, Value value) {
    if (auto *slot = resolve(name)) {
        *slot = std::move(value);
        return true;
    }
    return false;
}

/// @details La mémoire de pile reste constante quelle que soit la profondeur lexicale.
template <class Scope>
auto Environment::lookup(Scope *scope, const std::string &name) {
    using Slot = std::conditional_t<std::is_const_v<Scope>, const Value, Value>;
    for (; scope; scope = scope->parent_) {
        const auto it = scope->values_.find(name);
        if (it != scope->values_.end()) {
            return &it->second;
        }
    }
    return static_cast<Slot *>(nullptr);
}

/// @details Le premier emplacement rencontré peut être modifié directement.
Value *Environment::resolve(const std::string &name) {
    return lookup(this, name);
}

/// @details La recherche conserve la qualification constante sur toute la chaîne.
const Value *Environment::resolve(const std::string &name) const {
    return lookup(this, name);
}

} // namespace qilarium::runtime
