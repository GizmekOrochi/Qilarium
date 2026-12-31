/**
 * @file Modules.cpp
 * @brief Resolve module sources once and retain private bindings for exported functions.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

namespace qilarium::language::detail {

Datum Execution::exported(Unit unit, Text tail) {
    if (store.exports.empty()) {
        throw std::invalid_argument("export outside module");
    }
    auto &scope{store.scopes.back()};
    auto declared{tail};
    auto first{word(declared)};
    if (first == "const") {
        typeName(declared);
    }
    std::string name{};
    if (known(first) || first == "const") {
        name = word(declared);
        statement(slice(unit, tail));
    } else {
        name = first;
        finish(terminated(declared));
    }
    if (!scope.variables.contains(name) && !scope.functions.contains(name)) {
        throw std::invalid_argument("Unknown export " + name);
    }
    store.exports.back().insert(name);
    return {};
}

void Execution::importModule(const std::string &name) {
    std::shared_ptr<const source::Source> source{};
    if (auto it{machine.modules.find(name)}; it != machine.modules.end()) {
        source = it->second;
    } else {
        auto importer{machine.tree.get(*machine.parent).unit.source->id};
        source = std::make_shared<const source::Source>(engine.sources().resolve({name, importer}));
    }
    auto id{source->id.empty() ? name : source->id};
    if (!store.modules.contains(id)) {
        if (!store.loading.insert(id).second) {
            throw std::invalid_argument("Import cycle " + id);
        }
        auto before{machine.active};
        Scope local{store};
        store.exports.emplace_back();
        try {
            sequence({source, 0, source->text.size()});
            auto &module{store.scopes.back()};
            for (auto &[key, entries] : module.functions) {
                for (auto &[revision, function] : entries) {
                    if (function.module.empty()) {
                        function.module = id;
                    }
                }
            }
            for (auto &key : store.exports.back()) {
                module.publicNames.insert(key);
            }
            store.modules.emplace(id, module);
        } catch (...) {
            machine.active = before;
            store.loading.erase(id);
            store.exports.pop_back();
            throw;
        }
        store.loading.erase(id);
        store.exports.pop_back();
    }
    auto &module{store.modules.at(id)};
    auto &scope{store.scopes.back()};
    if (scope.imported.contains(id)) {
        return;
    }
    for (auto &key : module.publicNames) {
        if (scope.variables.contains(key) || scope.functions.contains(key)) {
            throw std::invalid_argument("Import name conflict " + key);
        }
    }
    for (auto &key : module.publicNames) {
        if (module.variables.contains(key)) {
            scope.variables.emplace(key, module.variables.at(key));
        }
        if (module.functions.contains(key)) {
            scope.functions.emplace(key, module.functions.at(key));
        }
    }
    scope.imported.insert(id);
}

} // namespace qilarium::language::detail
