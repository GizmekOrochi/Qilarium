/** @file TracePrinter.hpp
 *  @brief Render version history and executed units separately from program output.
 */
#pragma once

#include <iosfwd>

namespace qilarium::language {
class Interpreter;
class VersionHistory;
} // namespace qilarium::language

namespace qilarium::cli {

void printHistory(std::ostream &out, const language::VersionHistory &versions);
void printTrace(std::ostream &out, const language::Interpreter &vm, const language::VersionHistory &versions);

} // namespace qilarium::cli
