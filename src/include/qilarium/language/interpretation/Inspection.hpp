/// @file Inspection.hpp
/// @brief Read-only V0 syntax inspection for hosts, editors and the CLI.
#pragma once

#include "../definition/PreparedLanguage.hpp"

namespace qilarium::language {

/// Traversable projection of statement headers and the engine's Pratt expressions.
struct SyntaxNode {
    std::string kind{};
    std::string value{};
    std::vector<SyntaxNode> children{};
};

struct Inspection {
    SyntaxNode root{"Program"};
    std::size_t deferred{};
};

/// Parse available syntax without evaluating calls, reading input or resolving imports.
Inspection inspect(const source::Source &source, const PreparedLanguage &rules);

/// An expression may need an implicit semicolon even when the last line is a comment.
enum class InputState { Incomplete, Complete, NeedsTerminator };

/// Classify an interactive buffer without evaluating it. Throws on mismatched delimiters.
InputState inputState(std::string_view text);

inline bool needsMoreInput(std::string_view text) {
    return inputState(text) == InputState::Incomplete;
}

} // namespace qilarium::language
