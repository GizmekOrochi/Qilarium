/** @file SyntaxPrinter.cpp
 *  @brief Render the static inspection tree and token stream.
 */
#include <cli/output/SyntaxPrinter.hpp>
#include <cli/output/Formatting.hpp>

#include <qilarium/language/interpretation/Inspection.hpp>
#include <array>
#include <ostream>

namespace qilarium::cli {

void dumpTokens(std::ostream &out, const source::Source &source, const language::PreparedLanguage &rules) {
    static constexpr std::array names{"Identifier", "Keyword", "Symbol", "Integer", "Float", "String", "End", "Custom"};
    auto tokens{rules.rules().engine().tokenizeSource(source)};
    for (auto &token : tokens) {
        auto kind{token.tag.empty() ? names.at(static_cast<std::size_t>(token.kind)) : token.tag};
        out << token.line << ':' << token.column << "  " << kind << "  "
            << escaped(token.rawText.empty() ? token.text : token.rawText) << '\n';
    }
}

void dumpTree(std::ostream &out, const language::SyntaxNode &node, unsigned depth) {
    out << std::string(depth * 2, ' ') << node.kind;
    if (!node.value.empty()) {
        out << ' ' << escaped(node.value);
    }
    out << '\n';
    for (auto &child : node.children) {
        dumpTree(out, child, depth + 1);
    }
}

} // namespace qilarium::cli
