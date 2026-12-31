/** @file Formatting.cpp
 *  @brief Escape source excerpts and print non-void results.
 */
#include <cli/output/Formatting.hpp>

#include <qilarium/engine/execution/Value.hpp>
#include <iomanip>
#include <sstream>
#include <variant>

namespace qilarium::cli {

std::string escaped(std::string_view text) {
    std::ostringstream result{};
    result << '"';
    for (unsigned char ch : text) {
        switch (ch) {
        case '\n':
            result << "\\n";
            break;
        case '\r':
            result << "\\r";
            break;
        case '\t':
            result << "\\t";
            break;
        case '"':
        case '\\':
            result << '\\' << ch;
            break;
        default:
            if (ch < 32 || ch == 127) {
                result << "\\x" << std::hex << std::setw(2) << std::setfill('0') << unsigned(ch);
            } else {
                result << ch;
            }
        }
    }
    return result.str() + '"';
}

void display(std::ostream &out, const runtime::Value &value) {
    if (!std::holds_alternative<std::monostate>(value.data())) {
        out << value.toString() << '\n';
    }
}

} // namespace qilarium::cli
