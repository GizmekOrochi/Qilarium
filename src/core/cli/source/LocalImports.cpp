/** @file LocalImports.cpp
 *  @brief Resolve module paths relative to their importer and inside the entry directory.
 */
#include <cli/source/LocalImports.hpp>
#include <cli/source/SourceReader.hpp>

#include <qilarium/language/standard/StandardLanguage.hpp>
#include <qilarium/engine/EngineController.hpp>
#include <memory>
#include <stdexcept>
#include <utility>

namespace qilarium::cli {

language::LanguageDefinition withImports(const source::Source &entry) {
    namespace fs = std::filesystem;
    if (entry.id.starts_with('<')) {
        return language::standardLanguage();
    }
    auto root = fs::path(entry.id).parent_path();
    auto files = std::make_shared<controllers::EngineFeature>("cli.modules");
    files->onInstall([root](controllers::EngineController &engine) {
        engine.sources().resolver("local", [root](const source::SourceRequest &request) {
            auto from = fs::path(request.importer).parent_path();
            auto file = fs::canonical((from.empty() ? root : from) / request.specifier);
            if (relativeToRoot(file, root).empty()) {
                throw std::runtime_error("import outside program directory");
            }
            return readFile(file);
        });
    });
    auto features = language::standardLanguage().features();
    features.emplace(files->name(), language::Feature{files, {}, {}});
    return language::LanguageDefinition{std::move(features)};
}

} // namespace qilarium::cli
