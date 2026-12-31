/**
 * @file ProgramState.cpp
 * @brief Ownership of aggregate values, checked references and lexical environments.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

namespace qilarium::language::detail {

bool Datum::truth() const {
    if (type.name.ends_with('*')) {
        return !target.expired();
    }
    return raw.truthy();
}

Raw Datum::exportValue() const {
    if (type.name.ends_with("[]") || type.name == "list") {
        runtime::Array items{};
        items.reserve(fields.size());
        for (auto &item : fields) {
            items.push_back(item.second->value.exportValue());
        }
        return Raw{std::move(items)};
    }
    if (!fields.empty()) {
        runtime::Object properties{};
        for (auto &[name, field] : fields) {
            properties.emplace(name, field->value.exportValue());
        }
        return Raw{std::move(properties)};
    }
    return raw;
}

Datum Datum::copy() const {
    auto result{*this};
    result.place.reset();
    if (result.meta.kind == "property") {
        result.meta = {};
    }
    for (auto &[name, cell] : result.fields) {
        cell = std::make_shared<Cell>(cell->value.copy());
    }
    return result;
}

void Cell::store(Datum next) {
    if (constant) {
        throw std::invalid_argument("Cannot write to a constant");
    }
    if (value.type != next.type || value.fields.size() != next.fields.size()) {
        throw std::invalid_argument("Incompatible assignment");
    }
    if (value.fields.empty()) {
        next.place.reset();
        if (next.meta.kind == "property") {
            next.meta = {};
        }
        if (value.width) {
            next.width = value.width;
        }
        value = std::move(next);
    } else {
        // Preserve addresses of subobjects on assignment.
        auto snapshot{next.copy()};
        for (std::size_t i{}; i < value.fields.size(); ++i) {
            value.fields[i].second->store(std::move(snapshot.fields[i].second->value));
        }
    }
}

Location Store::find(Text name) const {
    for (auto i{scopes.size()}; i > 0; --i) {
        if (i - 1 < frames.back()) {
            i = 1;
        }
        if (i == 1 && !activeModule.empty()) {
            auto &captured{modules.at(activeModule).variables};
            if (auto it{captured.find(name)}; it != captured.end()) {
                return it->second;
            }
        }
        auto &vars{scopes[i - 1].variables};
        auto it{vars.find(name)};
        if (it != vars.end()) {
            return it->second;
        }
    }
    return {};
}

namespace {

void freeze(Cell &value) {
    value.constant = true;
    for (auto &part : value.value.fields) {
        freeze(*part.second);
    }
}

} // namespace

void Store::bind(std::string name, Datum value, bool constant) {
    auto cell{std::make_shared<Cell>(value.copy())};
    if (constant) {
        freeze(*cell);
    }
    if (!scopes.back().variables.emplace(name, std::move(cell)).second) {
        throw std::invalid_argument("Duplicate variable " + name);
    }
}

std::optional<Function> Store::lookup(Text name, VersionId id, const VersionHistory &history) const {
    for (auto i{scopes.size()}; i > 0; --i) {
        if (i - 1 < frames.back()) {
            i = 1;
        }
        auto &funcs{
            i == 1 && !activeModule.empty() && modules.at(activeModule).functions.contains(name)
                ? modules.at(activeModule).functions
                : scopes[i - 1].functions};
        auto found{funcs.find(name)};
        if (found == funcs.end()) {
            continue;
        }
        std::set<VersionId> pending{id}, seen{};
        while (!pending.empty()) {
            auto current{*pending.rbegin()};
            pending.erase(current);
            if (!seen.insert(current).second) {
                continue;
            }
            if (auto fn{found->second.find(current)}; fn != found->second.end()) {
                return fn->second;
            }
            auto &parents{history.get(current).parents};
            pending.insert(parents.begin(), parents.end());
        }
    }
    return {};
}

Scope::Scope(Store &data, bool frame) : data{data}, frame{frame} {
    data.scopes.emplace_back();
    if (frame) {
        data.frames.push_back(data.scopes.size() - 1);
    }
}

Scope::~Scope() {
    if (frame) {
        data.frames.pop_back();
    }
    data.scopes.pop_back();
}

} // namespace qilarium::language::detail

namespace qilarium::language {

ProgramState::ProgramState() : state_{std::make_unique<State>()} {}

ProgramState::~ProgramState() = default;

void ProgramState::pushScope() {
    state_->scopes.emplace_back();
}

void ProgramState::popScope() {
    if (state_->scopes.size() <= state_->frames.back() + 1) {
        throw std::logic_error("Cannot pop the root scope");
    }
    state_->scopes.pop_back();
}

void ProgramState::retain(std::shared_ptr<const PreparedLanguage> revision) {
    if (!revision) {
        throw std::invalid_argument("Cannot retain null rules");
    }
    auto [it, inserted]{state_->retained.emplace(revision->version(), revision)};
    if (!inserted && it->second != revision) {
        throw std::invalid_argument("Conflicting rule sets");
    }
}

assets::memory::MemoryController &ProgramState::memory(std::shared_ptr<const PreparedLanguage> revision) {
    retain(revision);
    auto &controller{state_->memory[revision->version()]};
    auto &rules{revision->rules()};
    if (!controller) {
        controller =
            std::make_unique<assets::memory::MemoryController>(rules.types(), rules.layouts(), rules.storage());
    }
    return *controller;
}

runtime::Value ProgramState::get(std::string_view name) const {
    return detail::read(state_->find(name)).exportValue();
}

TypeRevision ProgramState::typeOf(std::string_view name) const {
    return detail::read(state_->find(name)).type;
}

void ProgramState::set(std::string_view name, runtime::Value value) {
    auto cell{state_->find(name)};
    auto next{detail::read(cell)};
    if (next.width) {
        auto n{value.asInt64()};
        if (next.width < 64) {
            auto high{std::int64_t{1} << (next.width - 1)};
            if (n < -high || n >= high) {
                throw std::overflow_error("Host assignment exceeds declared width");
            }
        }
    } else if (
        (next.type.name != "string" && next.type.name != "bool" && next.type.name != "float") ||
        next.raw.data().index() != value.data().index()) {
        throw std::invalid_argument("Host assignment requires matching scalar storage");
    }
    next.raw = std::move(value);
    cell->store(std::move(next));
}

} // namespace qilarium::language
