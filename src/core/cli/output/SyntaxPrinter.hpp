/** @file SyntaxPrinter.hpp
 *  @brief Render the static inspection tree and token stream.
 */
#pragma once

#include <iosfwd>

namespace qilarium::language {
class PreparedLanguage;
struct SyntaxNode;
} // namespace qilarium::language

namespace qilarium::source {
struct Source;
} // namespace qilarium::source

namespace qilarium::cli {

void dumpTokens(std::ostream &out, const source::Source &source, const language::PreparedLanguage &rules);
void dumpTree(std::ostream &out, const language::SyntaxNode &node, unsigned depth = 0);

} // namespace qilarium::cli
