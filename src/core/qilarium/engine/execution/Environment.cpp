/**
 * @file Environment.cpp
 * @brief Declare, assign and iteratively resolve variables.
 */
#include "qilarium/engine/execution/Environment.hpp"

#include <stdexcept>
#include <type_traits>
#include <utility>

namespace qilarium::runtime {

/**
 * @details try_emplace avoids building a table entry for a duplicate key.
 */
bool Environment::define(std::string name, Value value) {
    if (name.empty()) {
        throw std::runtime_error("Environment::define: name cannot be empty");
    }
    return values_.try_emplace(std::move(name), std::move(value)).second;
}

/**
 * @details Assignment preserves the variable's address, including in an enclosing scope.
 */
bool Environment::assign(const std::string &name, Value value) {
    if (auto *slot{resolve(name)}) {
        *slot = std::move(value);
        return true;
    }
    return false;
}

/**
 * @details Stack space stays constant at any lexical depth.
 */
template <class Scope>
auto Environment::lookup(Scope *scope, const std::string &name) {
    using Slot = std::conditional_t<std::is_const_v<Scope>, const Value, Value>;
    for (; scope; scope = scope->parent_) {
        const auto it{scope->values_.find(name)};
        if (it != scope->values_.end()) {
            return &it->second;
        }
    }
    return static_cast<Slot *>(nullptr);
}

/**
 * @details The first matching location can be updated in place.
 */
Value *Environment::resolve(const std::string &name) {
    return lookup(this, name);
}

/**
 * @details Lookup preserves const qualification throughout the scope chain.
 */
const Value *Environment::resolve(const std::string &name) const {
    return lookup(this, name);
}

} // namespace qilarium::runtime
