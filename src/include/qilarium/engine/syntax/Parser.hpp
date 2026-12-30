/**
 * @file Parser.hpp
 * @brief Operator associativity used by Pratt parsing rules.
 *
 * Declares Associativity, DomainName, Unit, InfixRule, PostfixRule, ParseDomain.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_SYNTAX_PARSER_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_SYNTAX_PARSER_HPP

#include "../syntax/Node.hpp"
#include "../foundation/Ids.hpp"
#include "../foundation/registry/Registry.hpp"
#include "../foundation/registry/RegistryHelpers.hpp"
#include "../syntax/Token.hpp"

#include <functional>
#include <memory>
#include <utility>
#include <any>
#include <optional>
#include <typeindex>
#include <type_traits>
#include <concepts>
#include <variant>
#include <tuple>
#include <unordered_set>
#include <string>
#include <unordered_map>
#include <vector>

namespace qilarium::parser {

class ParserContext;
struct Grammar;

/**
 * @enum Associativity
 * @brief Operator associativity used by Pratt parsing rules.
 *
 * Associativity controls how operators with the same precedence are grouped
 * while parsing expressions.
 */
enum class Associativity {
    Left, /**< Groups operators from left to right, such as a - b - c. */

    Right, /**< Groups operators from right to left, such as a = b = c. */

    /**
     * @brief Prevents chaining operators with the same precedence.
     */
    None
};

// A plain key matches spelling (including "$int"). A TokenKind selects a
// lexer category. Keeping these alternatives distinct preserves dispatch order.
using RuleKey = std::variant<std::string, ids::TokenKind>;

struct DomainName {
    std::string value{};

    DomainName(std::string name) : value{std::move(name)} {}

    DomainName(const char *name) : value{name} {}

    DomainName(ids::ParseDomain name) : value{std::move(name.value)} {}
};

// The domain stores values in std::any. Require a concrete, copyable type.
// T comes from the explicit template argument, or defaults to the AST type.
// Non-deduced callback types let callers pass lambdas directly in both cases.
template <class T>
concept DomainValue = std::same_as<T, std::decay_t<T>> && std::copy_constructible<T> && !std::same_as<T, std::any>;

template <DomainValue T>
using RuleFn = std::type_identity_t<std::function<std::optional<T>(ParserContext &)>>;
template <DomainValue T>
using BinaryFn = std::type_identity_t<std::function<T(ParserContext &, T, const token::Token &, T)>>;
template <DomainValue T>
using UnaryFn = std::type_identity_t<std::function<T(ParserContext &, T, const token::Token &)>>;

// Source-compatible callback names for existing AST extensions.
using ParseFn = std::function<ast::NodePtr(ParserContext &)>;
using PrefixFn = ParseFn;
using InfixFn = BinaryFn<ast::NodePtr>;
using PostfixFn = UnaryFn<ast::NodePtr>;

// The registry and declarative grammar share these type-erased callbacks.
using SemanticValue = std::any;
using ParseResult = std::optional<SemanticValue>;

struct Unit {};

using ValueParseFn = std::function<ParseResult(ParserContext &)>;
using ValuePrefixFn = ValueParseFn;
using ValueInfixFn = std::function<SemanticValue(ParserContext &, SemanticValue, const token::Token &, SemanticValue)>;
using ValuePostfixFn = std::function<SemanticValue(ParserContext &, SemanticValue, const token::Token &)>;

template <class T>
T semanticAs(SemanticValue value) {
    if (auto p{std::any_cast<T>(&value)}) {
        return std::move(*p);
    }
    throw diagnostics::DiagnosticException(
        {diagnostics::DiagnosticSeverity::Error, "Unexpected semantic result type", {}, "parser.result-type"});
}

struct InfixRule {
    int precedence{}; /**< Binding strength of the operator. */

    Associativity associativity{Associativity::Left}; /**< Associativity used when parsing operators with equal precedence. */

    ValueInfixFn fn{}; /**< Function used to build the resulting AST node. */
};

/**
 * @struct PostfixRule
 * @brief Defines a postfix operator rule.
 */
struct PostfixRule {
    int precedence{}; /**< Binding strength of the postfix operator. */

    ValuePostfixFn fn{}; /**< Function used to transform the expression on the left. */
};

/**
 * @struct ParseDomain
 * @brief Collection of parsing rules belonging to a domain.
 *
 * A domain represents one parsing context, such as expressions, statements or
 * types. Each domain can contain direct rules, Pratt operators and fallback
 * rules.
 */
struct ParseDomain {
    std::type_index resultType{typeid(ast::NodePtr)};
    bool generic{};
    std::unordered_set<std::string> epsilon{};

    std::unordered_map<std::string, ValueParseFn> rules{}; /**< Direct parsing rules selected from the current token. */

    std::unordered_map<std::string, ValuePrefixFn> prefixes{}; /**< Rules used to begin Pratt expressions. */

    std::unordered_map<std::string, std::vector<ValuePrefixFn>> prefixFallbacks{}; /**< Transactional prefix candidates tried before the primary prefix rule. */

    std::unordered_map<std::string, InfixRule> infixes{}; /**< Infix operators available in this domain. */

    std::unordered_map<std::string, PostfixRule> postfixes{}; /**< Postfix operators available in this domain. */

    std::vector<ValueParseFn> fallbacks{}; /**< Rules tried in order when no direct rule matches. */
};

/**
 * @class ParserRegistry
 * @brief Registry of parser rules and Pratt parser operators.
 *
 * ParserRegistry stores parsing behavior by domain. Language features can add
 * their own rules without modifying the parser core.
 *
 * When parsing starts, the registry first tries direct rules, then Pratt
 * prefixes when available, and finally fallback rules.
 */
class ParserRegistry {
public:
    /**
     * @brief Creates a parser registry.
     *
     * @param duplicatePolicy Policy used when duplicate registrations occur.
     */
    explicit ParserRegistry(registry::DuplicatePolicy duplicatePolicy = registry::DuplicatePolicy::Error);
    ParserRegistry(const ParserRegistry &other);
    ParserRegistry &operator=(ParserRegistry other);

    bool isParsing() const noexcept {
        return activeParses_ != 0;
    }

    const Grammar *installedGrammar() const noexcept {
        return grammar_.get();
    }

    /**
     * @brief Whether a domain has a registered entry rule (not just a result type).
     */
    bool hasEntry(const std::string &name) const;

    /**
     * @brief Optional for typed rules. Required before using the erased value* adapters.
     */
    template <class T>
    void declareDomain(std::string domain) {
        declareDomain(std::move(domain), typeid(T));
    }

    void declareDomain(std::string domain, std::type_index type);

    // Compatibility for code that already supplies erased callbacks.
    registry::RegisterStatus valueRule(std::string domain, ids::TokenKind key, ValueParseFn fn, bool epsilon = false);
    registry::RegisterStatus valuePrefix(std::string domain, ids::TokenKind key, ValuePrefixFn fn);
    registry::RegisterStatus valuePrefixFallback(std::string domain, ids::TokenKind key, ValuePrefixFn fn);
    registry::RegisterStatus valueFallback(std::string domain, ValueParseFn fn);
    registry::RegisterStatus
    valueInfix(std::string domain, ids::TokenKind op, int precedence, Associativity associativity, ValueInfixFn fn);
    registry::RegisterStatus valuePostfix(std::string domain, ids::TokenKind op, int precedence, ValuePostfixFn fn);
    SemanticValue parseValue(ParserContext &, const std::string &, int minPrecedence = 0) const;

    void setDepthLimit(std::size_t limit) {
        ensureMutable();
        if (!limit) {
            throw std::invalid_argument("zero depth limit");
        }
        depthLimit_ = limit;
    }

    /**
     * @brief Register a rule in a domain returning T (AST by default).
     * The first typed registration fixes the domain type. Direct rules take
     * priority over Pratt parsing. Only a direct epsilon rule may succeed
     * without consuming input, apart from the existing AST convention at EOF.
     * A fallback may return std::nullopt to backtrack, even after consuming
     * tokens. A null AST pointer retains its historical rejection semantics.
     */
    template <DomainValue T = ast::NodePtr>
    registry::RegisterStatus rule(DomainName domain, RuleKey key, RuleFn<T> fn, bool epsilon = false) {
        return installRule(domain.value, key, eraseRule<T>(std::move(fn)), epsilon, typeid(T));
    }

    /**
     * @brief Try these callbacks in insertion order after direct and Pratt parsing.
     */
    template <DomainValue T = ast::NodePtr>
    registry::RegisterStatus fallback(DomainName domain, RuleFn<T> fn) {
        return installFallback(domain.value, eraseRule<T>(std::move(fn)), typeid(T));
    }

    /**
     * @brief Parse the first operand of a Pratt expression.
     */
    template <DomainValue T = ast::NodePtr>
    registry::RegisterStatus prefix(DomainName domain, RuleKey key, RuleFn<T> fn) {
        return installPrefix(domain.value, key, eraseRule<T>(std::move(fn)), typeid(T));
    }

    /**
     * @brief Try a speculative prefix before the primary prefix for this key.
     */
    template <DomainValue T = ast::NodePtr>
    registry::RegisterStatus prefixFallback(DomainName domain, RuleKey key, RuleFn<T> fn) {
        return installPrefixFallback(domain.value, key, eraseRule<T>(std::move(fn)), typeid(T));
    }

    /**
     * @brief Combine two T operands. Higher precedence binds more tightly.
     */
    template <DomainValue T = ast::NodePtr>
    registry::RegisterStatus infix(DomainName domain, RuleKey op, int precedence, BinaryFn<T> fn) {
        return infix<T>(std::move(domain), std::move(op), precedence, Associativity::Left, std::move(fn));
    }

    template <DomainValue T = ast::NodePtr>
    registry::RegisterStatus
    infix(DomainName domain, RuleKey op, int precedence, Associativity associativity, BinaryFn<T> fn) {
        ValueInfixFn erased{};
        if (fn) {
            erased = [fn = std::move(fn)](
                         ParserContext &c, SemanticValue a, const token::Token &t, SemanticValue b) -> SemanticValue {
                return fn(c, semanticAs<T>(std::move(a)), t, semanticAs<T>(std::move(b)));
            };
        }
        return installInfix(domain.value, op, precedence, associativity, std::move(erased), typeid(T));
    }

    /**
     * @brief Apply an operator to its preceding T operand.
     */
    template <DomainValue T = ast::NodePtr>
    registry::RegisterStatus postfix(DomainName domain, RuleKey op, int precedence, UnaryFn<T> fn) {
        ValuePostfixFn erased{};
        if (fn) {
            erased = [fn = std::move(fn)](ParserContext &c, SemanticValue a, const token::Token &t) -> SemanticValue {
                return fn(c, semanticAs<T>(std::move(a)), t);
            };
        }
        return installPostfix(domain.value, op, precedence, std::move(erased), typeid(T));
    }

    /**
     * @brief Parses according to a registered domain.
     *
     * The current token is converted to a parser key. The registry first tries
     * direct rules, then Pratt parsing when a prefix rule matches, and finally
     * the registered fallback functions.
     *
     * @param context Parsing context.
     * @param domain Domain name.
     * @param minPrecedence Minimum accepted precedence.
     * @return Parsed AST node.
     *
     * @throws std::runtime_error If the domain does not exist or no rule matches.
     */
    ast::NodePtr parse(ParserContext &context, const std::string &domain, int minPrecedence = 0) const;

    /**
     * @brief Parses according to a registered domain.
     *
     * This overload forwards the typed identifier to the string-based parser.
     *
     * @param context Parsing context.
     * @param domain Domain identifier.
     * @param minPrecedence Minimum accepted precedence.
     * @return Parsed AST node.
     */
    ast::NodePtr parse(ParserContext &context, const ids::ParseDomain &domain, int minPrecedence = 0) const;

private:
    friend struct Grammar;
    enum class GeneratedPhase { Direct, Prefix, Infix, Postfix };

    struct GeneratedRule {
        std::string domain{};
        std::string key{};
        GeneratedPhase phase{};
    };

    std::vector<GeneratedRule> generatedRules_{};
    std::shared_ptr<const Grammar> grammar_{};
    void clearGeneratedRules();
    void ensureNotGenerated(const std::string &domain, const std::string &key, GeneratedPhase phase) const;
    void rememberGeneratedRule(std::string domain, std::string key, GeneratedPhase phase);

    /**
     * @brief Converts a token to the generic key used by parser rules.
     *
     * Literal and identifier kinds use stable keys such as "$int" or
     * "$identifier". Symbols use their original text.
     *
     * @param token Token to convert.
     * @return Parser rule key.
     */
    static std::string tokenKey(const token::Token &token);

    /**
     * @brief Parses an expression using Pratt precedence rules.
     *
     * Parsing begins with a prefix rule. Postfix and infix operators are then
     * consumed while their precedence is high enough for the current parse.
     *
     * @param context Parsing context.
     * @param domain Active parse domain.
     * @param rules Rules belonging to the domain.
     * @param minPrecedence Minimum precedence accepted by this parse call.
     * @return Parsed expression node.
     */
    ParseResult
    parsePratt(ParserContext &context, const std::string &domain, const ParseDomain &rules, int minPrecedence) const;

    void ensureMutable() const;
    mutable std::size_t activeParses_{};

    template <DomainValue T>
    static ValueParseFn eraseRule(RuleFn<T> fn) {
        if (!fn) {
            return {};
        }
        return [fn = std::move(fn)](ParserContext &c) -> ParseResult {
            auto result{fn(c)};
            if (!result) {
                return std::nullopt;
            }
            if constexpr (std::same_as<T, ast::NodePtr>) {
                if (!*result) {
                    return std::nullopt;
                }
            }
            return SemanticValue{std::move(*result)};
        };
    }

    // An erased callback has no static result type and needs a declared domain.
    using ResultType = std::optional<std::type_index>;
    ParseDomain &domainFor(const std::string &name, ResultType type);
    registry::RegisterStatus
    installRule(const std::string &, const RuleKey &, ValueParseFn, bool epsilon, ResultType = {});
    registry::RegisterStatus installPrefix(const std::string &, const RuleKey &, ValuePrefixFn, ResultType = {});
    registry::RegisterStatus
    installPrefixFallback(const std::string &, const RuleKey &, ValuePrefixFn, ResultType = {});
    registry::RegisterStatus installFallback(const std::string &, ValueParseFn, ResultType = {});
    registry::RegisterStatus
    installInfix(const std::string &, const RuleKey &, int, Associativity, ValueInfixFn, ResultType = {});
    registry::RegisterStatus installPostfix(const std::string &, const RuleKey &, int, ValuePostfixFn, ResultType = {});

    std::size_t depthLimit_{512};
    std::unordered_map<std::string, ParseDomain> domains_{};
    registry::DuplicatePolicy duplicatePolicy_{};
};

/**
 * @class ParserContext
 * @brief Maintains parser state while consuming tokens.
 *
 * ParserContext owns the token sequence and tracks the current position. It
 * also provides helper functions for lookahead, consumption and recursive
 * parsing through the associated ParserRegistry.
 *
 * The context guarantees that the token stream always ends with an End token.
 */
class ParserContext {
public:
    /**
     * @brief Creates a parsing context.
     *
     * If the supplied token sequence is empty or does not already end with an
     * End token, one is added automatically.
     *
     * @param tokens Input token sequence.
     * @param registry Parser rule registry.
     */
    ParserContext(std::vector<token::Token> tokens, const ParserRegistry &registry);
    ParserContext(std::vector<token::Token>, const ParserRegistry &&) = delete; // Borrow only lvalues.

    /**
     * @brief Returns the token currently being parsed.
     *
     * @return Current token.
     */
    const token::Token &cur() const;

    /**
     * @brief Returns a token at a lookahead offset.
     *
     * The parser position is not changed. If the requested position is beyond
     * the available tokens, the final End token is returned.
     *
     * @param offset Lookahead distance.
     * @return Requested token or the end token if out of range.
     */
    const token::Token &peek(std::size_t offset = 1) const;

    /**
     * @brief Checks whether parsing reached the end of the token stream.
     *
     * @return True when the current token is the End token.
     */
    bool end() const;

    std::size_t position() const noexcept {
        return pos_;
    }

    bool checkKind(const ids::TokenKind &) const;
    const token::Token &consumeKind(const ids::TokenKind &);
    SemanticValue parseValue(const std::string &domain, int minPrecedence = 0);

    template <class T>
    T parseAs(const std::string &domain, int minPrecedence = 0) {
        return semanticAs<T>(parseValue(domain, minPrecedence));
    }

    /**
     * @brief Tests the current token spelling without consuming it.
     * String spellings include quotes. Use cur().text for the decoded value.
     *
     * @param value Expected token text.
     * @return True if the token matches.
     */
    bool check(const std::string &value) const;

    /**
     * @brief Consumes and returns the current token.
     *
     * The parser position moves forward unless the current token is already the
     * final End token.
     *
     * @return Consumed token.
     */
    const token::Token &advance();

    /**
     * @brief Consumes a token with the spelling accepted by check().
     *
     * The token is checked before advancing the parser position.
     *
     * @param value Expected token text.
     * @return Consumed token.
     *
     * @throws std::runtime_error If the current token does not match.
     */
    const token::Token &consume(const std::string &value);

    /**
     * @brief Consumes a token with a specific kind.
     *
     * The token kind is checked before advancing the parser position.
     *
     * @param kind Expected token kind.
     * @return Consumed token.
     *
     * @throws std::runtime_error If the current token kind does not match.
     */
    const token::Token &consumeKind(token::Kind kind);

    /**
     * @brief Parses using the specified domain.
     *
     * This forwards parsing to the associated ParserRegistry while keeping the
     * current token position in this context.
     *
     * @param domain Parse domain name.
     * @param minPrecedence Minimum accepted precedence.
     * @return Parsed AST node.
     */
    ast::NodePtr parse(const std::string &domain, int minPrecedence = 0);

    /**
     * @brief Parses using the specified typed domain identifier.
     *
     * @param domain Parse domain identifier.
     * @param minPrecedence Minimum accepted precedence.
     * @return Parsed AST node.
     */
    ast::NodePtr parse(const ids::ParseDomain &domain, int minPrecedence = 0);

private:
    friend class ParserRegistry;

    std::vector<token::Token> tokens_{};
    std::size_t pos_{};
    std::vector<std::tuple<std::string, std::size_t, int>> active_{};
    const ParserRegistry &registry_;
};

/**
 * @class Parser
 * @brief High-level parser entry point.
 *
 * Parser owns no parsing rules itself. It keeps a reference to a configured
 * ParserRegistry and starts parsing from one selected domain.
 */
class Parser {
public:
    /**
     * @brief Creates a parser.
     *
     * @param registry Parser rule registry.
     * @param startDomain Initial parse domain.
     *
     * @throws std::runtime_error If the start domain is empty.
     */
    Parser(const ParserRegistry &registry, std::string startDomain);
    Parser(const ParserRegistry &&, std::string) = delete; // Borrow only lvalues.

    /**
     * @brief Creates a parser using a typed start domain identifier.
     *
     * @param registry Parser rule registry.
     * @param startDomain Initial parse domain.
     */
    Parser(const ParserRegistry &registry, const ids::ParseDomain &startDomain);
    Parser(const ParserRegistry &&, const ids::ParseDomain &) = delete;

    /**
     * @brief Parses an entire token stream.
     *
     * A temporary ParserContext is created and parsing starts from the configured
     * start domain. The parse succeeds only if the resulting AST consumes the
     * complete token stream.
     *
     * @param tokens Input tokens.
     * @return Root AST node.
     *
     * @throws std::runtime_error If unconsumed tokens remain.
     */
    ast::NodePtr parse(std::vector<token::Token> tokens) const;

    /**
     * @brief Parses only the first matching part of a token stream.
     *
     * Unlike parse(), this function does not require parsing to reach the End
     * token and is useful when a caller intentionally wants a partial parse.
     *
     * @param tokens Input tokens.
     * @return Parsed AST node.
     */
    ast::NodePtr parsePartial(std::vector<token::Token> tokens) const;
    SemanticValue parseValue(std::vector<token::Token> tokens) const;
    SemanticValue parsePartialValue(std::vector<token::Token> tokens) const;

    template <class T>
    T parseAs(std::vector<token::Token> tokens) const {
        return semanticAs<T>(parseValue(std::move(tokens)));
    }

private:
    const ParserRegistry &registry_;
    std::string startDomain_{};
};

} // namespace qilarium::parser

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_SYNTAX_PARSER_HPP
