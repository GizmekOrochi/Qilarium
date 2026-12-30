/**
 * @file Ids.hpp
 * @brief Strong wrapper for an AST node kind identifier.
 *
 * Declares TokenKind, NodeKind, FieldName, ParseDomain, Operation, ControlSignalKind.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_FOUNDATION_IDS_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_FOUNDATION_IDS_HPP

#include <string>
#include <utility>

namespace qilarium::ids {

struct TokenKind {
    std::string value{};

    explicit TokenKind(std::string name) : value{std::move(name)} {}

    bool operator==(const TokenKind &) const = default;
};

/**
 * @struct NodeKind
 * @brief Strong wrapper for an AST node kind identifier.
 *
 * Using a dedicated type makes APIs clearer and prevents node kind names from
 * being accidentally confused with other string-based identifiers.
 */
struct NodeKind {
    std::string value{}; /**< Stored identifier value. */

    /**
     * @brief Creates a node kind identifier.
     *
     * @param name Identifier value.
     */
    explicit NodeKind(std::string name) : value{std::move(name)} {}
};

/**
 * @struct FieldName
 * @brief Strong wrapper for an AST field name.
 *
 * FieldName distinguishes AST field identifiers from regular strings and from
 * other identifier types used by the engine.
 */
struct FieldName {
    std::string value{}; /**< Stored identifier value. */

    /**
     * @brief Creates a field name identifier.
     *
     * @param name Identifier value.
     */
    explicit FieldName(std::string name) : value{std::move(name)} {}
};

/**
 * @struct ParseDomain
 * @brief Strong wrapper for a parser domain identifier.
 *
 * Parse domains group parser rules by purpose, for example expressions,
 * statements or types.
 */
struct ParseDomain {
    std::string value{}; /**< Stored identifier value. */

    /**
     * @brief Creates a parse domain identifier.
     *
     * @param name Identifier value.
     */
    explicit ParseDomain(std::string name) : value{std::move(name)} {}
};

/**
 * @struct Operation
 * @brief Strong wrapper for an operation or instruction identifier.
 *
 * Operation is used to name generic IR operations without exposing plain
 * strings throughout the public API.
 */
struct Operation {
    std::string value{}; /**< Stored identifier value. */

    /**
     * @brief Creates an operation identifier.
     *
     * @param name Identifier value.
     */
    explicit Operation(std::string name) : value{std::move(name)} {}
};

/**
 * @struct ControlSignalKind
 * @brief Strong wrapper for a runtime control-signal identifier.
 *
 * ControlSignalKind keeps language-defined non-local control-flow names
 * distinct from unrelated string identifiers used by the engine.
 */
struct ControlSignalKind {
    std::string value{}; /**< Stored identifier value. */

    /**
     * @brief Creates a control-signal identifier.
     *
     * @param name Identifier value.
     */
    explicit ControlSignalKind(std::string name) : value{std::move(name)} {}
};

} // namespace qilarium::ids

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_FOUNDATION_IDS_HPP
