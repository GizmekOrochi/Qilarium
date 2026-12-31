#include <qilarium/language/packaging/EmbeddedProgram.hpp>
#include <qilarium/language/Language.hpp>

#include <map>
#include <set>
#include <stdexcept>
#include <string_view>

namespace qilarium::language {
namespace {

// Bundle paths have the same meaning on every host and never name a host file.
std::string normalize(std::string_view path, std::string_view importer = {}) {
    if (path.empty() || path.front() == '/' || path.find_first_of("\\:") != path.npos ||
        path.find('\0') != path.npos) {
        throw std::invalid_argument("Invalid embedded source path");
    }
    std::string combined{};
    if (auto slash{importer.rfind('/')}; slash != importer.npos) {
        combined = importer.substr(0, slash + 1);
    }
    combined += path;
    std::vector<std::string> parts{};
    std::string_view remaining{combined};
    while (!remaining.empty()) {
        auto slash{remaining.find('/')};
        auto part{remaining.substr(0, slash)};
        if (part == "..") {
            if (parts.empty()) {
                throw std::invalid_argument("import outside embedded program directory");
            }
            parts.pop_back();
        } else if (!part.empty() && part != ".") {
            parts.emplace_back(part);
        }
        if (slash == remaining.npos) {
            break;
        }
        remaining.remove_prefix(slash + 1);
    }
    std::string result{};
    for (auto &part : parts) {
        if (!result.empty()) {
            result += '/';
        }
        result += part;
    }
    if (result.empty()) {
        throw std::invalid_argument("Invalid embedded source path");
    }
    return result;
}

source::Source asSource(const EmbeddedSource &item) {
    return {item.path, item.path, item.text};
}

} // namespace

EmbeddedProgram::EmbeddedProgram(EmbeddedSource entry, std::vector<EmbeddedSource> modules)
    : entry_{std::move(entry)}, modules_{std::move(modules)} {
    entry_.path = normalize(entry_.path);
    std::set<std::string> paths{entry_.path};
    for (auto &module : modules_) {
        module.path = normalize(module.path);
        if (!paths.insert(module.path).second) {
            throw std::invalid_argument("Duplicate embedded source " + module.path);
        }
    }
}

runtime::Value EmbeddedProgram::run(std::istream &input, std::ostream &output) const {
    using Sources = std::map<std::string, source::Source, std::less<>>;
    auto sources{std::make_shared<Sources>()};
    sources->emplace(entry_.path, asSource(entry_));
    for (auto &module : modules_) {
        sources->emplace(module.path, asSource(module));
    }
    auto files{std::make_shared<controllers::EngineFeature>("cli.modules")};
    files->onInstall([sources](controllers::EngineController &engine) {
        engine.sources().resolver("embedded", [sources](const source::SourceRequest &request) {
            auto path{normalize(request.specifier, request.importer)};
            auto found{sources->find(path)};
            if (found == sources->end()) {
                throw std::runtime_error("Module not included in embedded program: " + path);
            }
            return found->second;
        });
    });
    auto features{standardLanguage().features()};
    features.emplace(files->name(), Feature{files, {}, {}});
    Language language{LanguageDefinition{std::move(features)}};
    auto interpreter{language.interpreter()};
    interpreter->setInput(input);
    interpreter->setOutput(output);
    return interpreter->run(asSource(entry_));
}

} // namespace qilarium::language
