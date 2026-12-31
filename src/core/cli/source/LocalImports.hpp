/** @file LocalImports.hpp
 *  @brief Install a restricted local module resolver for file entry points.
 */
#pragma once

namespace qilarium::language {
class LanguageDefinition;
}

namespace qilarium::source {
struct Source;
}

namespace qilarium::cli {

language::LanguageDefinition withImports(const source::Source &entry);

} // namespace qilarium::cli
