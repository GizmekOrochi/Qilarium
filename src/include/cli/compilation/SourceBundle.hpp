/** @file SourceBundle.hpp
 *  @brief Collect portable embedded sources and track the files protected during linking.
 */
#pragma once

#include <qilarium/language/packaging/EmbeddedProgram.hpp>
#include <filesystem>
#include <set>
#include <vector>

namespace qilarium::cli {

struct SourceBundle {
    language::EmbeddedSource entry;
    std::vector<language::EmbeddedSource> modules;
    std::set<std::filesystem::path> inputs;
};

SourceBundle loadBundle(const std::filesystem::path &entry, const std::vector<std::filesystem::path> &modules);

} // namespace qilarium::cli
