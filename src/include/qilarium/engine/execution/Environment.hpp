/**
 * @file Environment.hpp
 * @brief Own local variables and resolve names in enclosing scopes.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_ENVIRONMENT_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_ENVIRONMENT_HPP

#include "Value.hpp"

#include <string>
#include <unordered_map>

namespace qilarium::runtime {

/**
 * @class Environment
 * @brief Local variables linked to a chain of borrowed parent scopes.
 *
 * A scope can hide a name in its parent. Value addresses remain valid
 * when inserting new names, including when the table rehashes.
 * @pre Parents must stay alive at stable addresses and form an acyclic chain.
 */
class Environment {
public:
    /**
     * @brief Create an empty local scope.
     * @param parent Borrowed enclosing scope, or @c nullptr for the root.
     */
    explicit Environment(Environment *parent = nullptr) noexcept : parent_{parent} {}

    /**
     * @brief Declare a variable in this scope alone.
     * @param name Nonempty local name.
     * @param value Initial value to transfer.
     * @return True on insertion, false if the name already exists locally.
     * @throws std::runtime_error If the name is empty.
     */
    bool define(std::string name, Value value);

    /**
     * @brief Replace the nearest visible variable with this name.
     * @param name Name to search for starting in this scope.
     * @param value Replacement value.
     * @return False for an unknown name. No variable is created.
     */
    bool assign(const std::string &name, Value value);

    /**
     * @brief Search the scope chain for a writable value.
     * @param name Exact variable name.
     * @return Borrowed address valid until the owning scope is destroyed, or @c nullptr.
     */
    Value *resolve(const std::string &name);

    /**
     * @brief Find a variable for read-only access without copying its value.
     * @param name Exact variable name.
     * @return Const address of the nearest visible variable, or @c nullptr.
     */
    const Value *resolve(const std::string &name) const;

private:
    /**
     * @brief Share an iterative lookup between the two resolve() overloads.
     * @tparam Scope Environment with the caller's const qualification.
     * @param scope First scope to search.
     * @param name Name to find.
     * @return Pointer with matching const qualification, or @c nullptr.
     */
    template <class Scope>
    static auto lookup(Scope *scope, const std::string &name);

    Environment *parent_{};                           /**< Non-owning link to the enclosing scope. */
    std::unordered_map<std::string, Value> values_{}; /**< Variables declared in this scope. */
};

} // namespace qilarium::runtime

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_ENVIRONMENT_HPP
