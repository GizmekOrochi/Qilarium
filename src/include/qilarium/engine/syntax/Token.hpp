/**
 * @file Token.hpp
 * @brief Categories of lexical tokens produced by the lexer.
 *
 * Declares Kind, Token.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_SYNTAX_TOKEN_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_SYNTAX_TOKEN_HPP

#include "../foundation/Diagnostic.hpp"

#include <string>

namespace qilarium::token {

/**
 * @enum Kind
 * @brief Categories of lexical tokens produced by the lexer.
 *
 * The token kind describes the general role of a token without storing
 * language-specific meaning. Keywords and symbols are distinguished from
 * identifiers and literal values so later parsing stages can handle them
 * appropriately.
 */
enum class Kind {
    Identifier, /**< Identifier token, such as a variable or function name. */

    Keyword, /**< Reserved language keyword registered by the active language. */

    Symbol, /**< Punctuation or operator symbol. */

    Integer, /**< Integer literal. */

    Float, /**< Floating-point literal. */

    String, /**< String literal. */

    End, /**< End-of-input marker used to safely terminate token streams. */
    Custom
};

/**
 * @struct Token
 * @brief Represents a single lexical token produced by the lexer.
 *
 * A token stores its category, original text and optional literal suffix.
 * Source information is kept so later stages can report diagnostics at the
 * location where the token appeared.
 */
struct Token {
    Kind kind{Kind::End}; /**< General category of the token. */

    std::string text{}; /**< Semantic token spelling; legacy recognizers may decode or transform it. */

    /**
     * @brief Optional suffix attached to a literal.
     *
     * This can be used by language features to interpret values such as
     * numeric or string literals without hardcoding their meaning in the lexer.
     */
    std::string suffix{};

    diagnostics::SourceSpan span{}; /**< Full source range occupied by the token. */

    int line{1}; /**< One-based source line where the token starts. */

    int column{1}; /**< One-based source column where the token starts. */

    /**
     * @brief Optional extension-defined token class used by parser registries.
     * When non-empty, parsers may dispatch on this tag before the coarse Kind.
     */
    std::string tag{};

    std::string rawText{}; /**< Exact source bytes, including any delimiters and suffixes. */

    /**
     * @brief Match string literals with their quotes. Their decoded contents are data.
     */
    const std::string &syntaxText() const noexcept {
        return kind == Kind::String ? rawText : text;
    }
};

} // namespace qilarium::token

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_SYNTAX_TOKEN_HPP
