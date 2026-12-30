/**
 * @file Symbols.hpp
 * @brief Generic lexical-scope graph, independent from runtime environments.
 *
 * Declares ScopeId, SymbolId, ScopeRecord, ScopeGraph, SymbolRecord, SymbolTable.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_SEMANTICS_SYMBOLS_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_SEMANTICS_SYMBOLS_HPP

#include "qilarium/engine/foundation/Metadata.hpp"
#include "qilarium/engine/foundation/registry/Registry.hpp"
#include "qilarium/engine/syntax/Node.hpp"

#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace qilarium::semantics {

struct ScopeId {
    std::uint32_t value{};
    friend bool operator==(const ScopeId &, const ScopeId &) = default;
};

struct SymbolId {
    std::uint32_t value{};
    friend bool operator==(const SymbolId &, const SymbolId &) = default;
};

struct ScopeRecord {
    ScopeId id{};
    std::optional<ScopeId> parent{};
    const ast::Node *owner{};
    metadata::MetadataStore metadata{};
};

/**
 * @class ScopeGraph
 * @brief Generic lexical-scope graph, independent from runtime environments.
 */
class ScopeGraph final {
public:
    /**
     * @brief Create a scope with an optional parent and owning AST node.
     *
     * @param parent Enclosing scope, if this scope has a parent.
     * @param owner AST node that owns this lexical scope, if present.
     * @return Identifier of the new scope.
     */
    ScopeId create(std::optional<ScopeId> parent = std::nullopt, const ast::Node *owner = nullptr);

    /**
     * @brief Associate a node with its lexical scope.
     *
     * @param node AST node associated with the requested scope or operation.
     * @param scope Scope whose local declarations are considered.
     */
    void bind(const ast::Node &node, ScopeId scope);

    /**
     * @brief Locate a record by ID without requiring that it exist.
     *
     * @param id Identifier of the record to look up.
     */
    const ScopeRecord *find(ScopeId id) const noexcept;

    /**
     * @brief Retrieve the required entry and report a missing or incompatible entry.
     *
     * @param id Identifier of the record to look up.
     */
    const ScopeRecord &require(ScopeId id) const;

    /**
     * @brief Look up the lexical scope associated with a node.
     *
     * @param node AST node associated with the requested scope or operation.
     * @return Associated scope ID, or an empty optional if the node is unbound.
     */
    std::optional<ScopeId> scopeOf(const ast::Node &node) const noexcept;

    /**
     * @brief Follow one scope link towards the root.
     *
     * @param id Identifier of the record to look up.
     * @return Enclosing scope ID, or an empty optional for a root.
     */
    std::optional<ScopeId> parentOf(ScopeId id) const;

    /**
     * @brief Collect enclosing scopes, optionally starting with the scope itself.
     *
     * @param id Identifier of the record to look up.
     * @param includeSelf Whether the requested scope appears in its own ancestry.
     * @return Scope IDs encountered along the parent chain.
     */
    std::vector<ScopeId> ancestors(ScopeId id, bool includeSelf = false) const;

private:
    // References returned by find()/require() must survive create().
    std::deque<ScopeRecord> scopes_{};
    std::unordered_map<const ast::Node *, ScopeId> nodeScopes_{};
};

struct SymbolRecord {
    SymbolId id{};
    std::string name{};
    std::string category{};
    ScopeId scope{};
    const ast::Node *declaration{};
    metadata::MetadataStore metadata{};
};

/**
 * @class SymbolTable
 * @brief Generic symbol index layered over ScopeGraph. It provides lexical lookup but
 * does not prescribe declaration kinds, visibility, overload rules, or types.
 */
class SymbolTable final {
public:
    /**
     * @brief Constructs a `SymbolTable` instance.
     *
     * @param scopes Scope graph used to follow enclosing declarations.
     */
    explicit SymbolTable(const ScopeGraph &scopes) : scopes_{&scopes} {}

    SymbolTable(const ScopeGraph &&) = delete; // Cannot borrow a temporary graph.

    /**
     * @brief Add a named symbol and associate it with its declaring scope.
     *
     * @param name Name used to identify the entry.
     * @param scope Scope whose local declarations are considered.
     * @param category Symbol classification used by semantic analysis.
     * @param declaration AST node introducing the symbol, when available.
     * @return Identifier of the newly declared symbol.
     */
    SymbolId
    declare(std::string name, ScopeId scope, std::string category = {}, const ast::Node *declaration = nullptr);

    /**
     * @brief Locate a record by ID without requiring that it exist.
     *
     * @param id Identifier of the record to look up.
     */
    const SymbolRecord *find(SymbolId id) const noexcept;

    /**
     * @brief Retrieve the required entry and report a missing or incompatible entry.
     *
     * @param id Identifier of the record to look up.
     */
    const SymbolRecord &require(SymbolId id) const;

    /**
     * @brief Look up a name without following enclosing scope links.
     *
     * @param name Name used to identify the entry.
     * @param scope Scope whose local declarations are considered.
     * @return Symbols with that name declared directly in the given scope.
     */
    std::vector<SymbolId> lookupLocal(const std::string &name, ScopeId scope) const;

    /**
     * @brief Resolve a name from a starting scope through its enclosing scopes.
     *
     * @param name Name used to identify the entry.
     * @param from Scope where the name search begins.
     * @return Matching visible symbol IDs.
     */
    std::vector<SymbolId> resolve(const std::string &name, ScopeId from) const;

    /**
     * @brief Find the first visible symbol for a name.
     *
     * @param name Name used to identify the entry.
     * @param from Scope where the name search begins.
     * @return First matching symbol ID, or an empty optional if none is visible.
     */
    std::optional<SymbolId> resolveFirst(const std::string &name, ScopeId from) const;

    /**
     * @brief Look up a symbol for an in-place update.
     *
     * @param id Identifier of the record to look up.
     */
    SymbolRecord &mutableRecord(SymbolId id);

private:
    struct ScopeNameKey {
        std::uint32_t scope{};
        std::string name{};
        friend bool operator==(const ScopeNameKey &, const ScopeNameKey &) = default;
    };

    struct ScopeNameHash {
        /**
         * @brief Invokes the callable object.
         *
         * @param key Key whose hash is requested.
         * @return Hash of the supplied key.
         */
        std::size_t operator()(const ScopeNameKey &key) const noexcept;
    };

    const ScopeGraph *scopes_{};
    // References returned by find()/require()/mutableRecord() must survive declare().
    std::deque<SymbolRecord> symbols_{};
    std::unordered_map<ScopeNameKey, std::vector<SymbolId>, ScopeNameHash> byScopeName_{};
};

} // namespace qilarium::semantics

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_SEMANTICS_SYMBOLS_HPP
