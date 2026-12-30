/**
 * @file Inspection.hpp
 * @brief Read-only V0 syntax inspection for hosts, editors and the CLI.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_INSPECTION_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_INSPECTION_HPP

#include "../definition/PreparedLanguage.hpp"

namespace qilarium::language {

/**
 * @struct SyntaxNode
 * @brief Traversable projection of statement headers and the engine's Pratt expressions.
 */
struct SyntaxNode {
    std::string kind{}; /**< Syntax category, for example Binary, Literal or Deferred. */
    std::string value{}; /**< Node-specific text such as an operator spelling. */
    std::vector<SyntaxNode> children{}; /**< Subexpressions or statements in inspection order. */
};

/**
 * @struct Inspection
 * @brief Result of examining source under a prepared language revision.
 */
struct Inspection {
    SyntaxNode root{"Program"}; /**< Top-level node containing the inspected statements. */
    std::size_t deferred{}; /**< Number of units left for deferred interpretation. */
};

/**
 * @brief Parse available syntax without evaluating calls, reading input or resolving imports.
 *
 * @param[in] source Source text to inspect.
 * @param[in] rules Prepared rules used for recognizing syntax.
 * @return A syntax tree and count of deferred units.
 */
Inspection inspect(const source::Source &source, const PreparedLanguage &rules);

/**
 * @enum InputState
 * @brief An expression may need an implicit semicolon even when the last line is a comment.
 */
enum class InputState {
    Incomplete,      /**< Continue collecting source before submitting this unit. */
    Complete,        /**< The current buffer can be submitted as written. */
    NeedsTerminator  /**< Append a semicolon to finish the current unit. */
};

/**
 * @brief Classify an interactive buffer without evaluating it. Throws on mismatched delimiters.
 *
 * @param[in] text Accumulated interactive input, including earlier lines.
 * @retval InputState::Incomplete More source is required, for example to close a string.
 * @retval InputState::Complete The buffer can be submitted as written.
 * @retval InputState::NeedsTerminator The host can append a semicolon.
 * @throws std::invalid_argument On an unexpected closing delimiter.
 */
InputState inputState(std::string_view text);

/**
 * @brief Test whether the host needs to collect more source lines.
 * @param[in] text Current interactive buffer.
 * @return True only for InputState::Incomplete. A missing terminator alone returns false.
 */
inline bool needsMoreInput(std::string_view text) {
    return inputState(text) == InputState::Incomplete;
}

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_INSPECTION_HPP
