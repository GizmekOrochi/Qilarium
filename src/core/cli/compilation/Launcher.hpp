/** @file Launcher.hpp
 *  @brief Serialize a bundle into a native application entry point.
 */
#pragma once

#include <qilarium/language/packaging/EmbeddedProgram.hpp>
#include <iosfwd>
#include <vector>

namespace qilarium::cli {

/** @brief Emit data-only C++ source arrays plus a small native application entry point. */
void writeLauncher(std::ostream &out, const language::EmbeddedSource &entry,
                   const std::vector<language::EmbeddedSource> &modules);

} // namespace qilarium::cli
