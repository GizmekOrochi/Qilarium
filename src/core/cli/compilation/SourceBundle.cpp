/** @file SourceBundle.cpp
 *  @brief Load explicit modules relative to the entry point without executing the program.
 */
#include <cli/compilation/SourceBundle.hpp>
#include <cli/source/SourceReader.hpp>

#include <stdexcept>
#include <utility>

namespace qilarium::cli {
namespace fs = std::filesystem;
namespace {

language::EmbeddedSource load(const fs::path &file, const fs::path &root) {
    auto relative = relativeToRoot(file, root);
    if (relative.empty()) {
        throw std::invalid_argument("Module outside program directory: " + file.string());
    }
    auto path = relative.generic_string();
    if (path.find_first_of("\\:") != path.npos) {
        throw std::invalid_argument("Invalid module path " + path);
    }
    return {std::move(path), readBytes(file)};
}

} // namespace

SourceBundle loadBundle(const fs::path &entry, const std::vector<fs::path> &modules) {
    if (entry.empty() || entry == "-") {
        throw std::invalid_argument("compile requires a source file");
    }
    if (!fs::is_regular_file(entry)) {
        throw std::runtime_error("cannot open file " + entry.string());
    }
    auto input = fs::canonical(entry);
    auto root = input.parent_path();
    SourceBundle bundle{load(input, root), {}, {input}};
    for (const auto &module : modules) {
        auto file = fs::canonical(root / module);
        if (!bundle.inputs.insert(file).second) {
            throw std::invalid_argument("Duplicate embedded source " + file.string());
        }
        bundle.modules.push_back(load(file, root));
    }
    // Apply the same bundle validation used by the generated host.
    (void)language::EmbeddedProgram{bundle.entry, bundle.modules};
    return bundle;
}

} // namespace qilarium::cli
