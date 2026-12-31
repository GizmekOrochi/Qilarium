/**
 * @file Properties.cpp
 * @brief Bridge program cells and copy-on-write language descriptors.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

#include <limits>

namespace qilarium::language::detail {

Datum Execution::handle(std::string kind, VersionId id, std::string key, bool live) const {
    Datum result{make("handle", Raw::integer64(static_cast<std::int64_t>(id)))};
    result.meta = {std::move(kind), id, std::move(key), {}, live, {}};
    return result;
}

Datum Execution::strings(const std::vector<std::string> &values) const {
    auto list{make("list")};
    for (auto &item : values) {
        list.fields.emplace_back("", std::make_shared<Cell>(string(item), true));
    }
    return list;
}

Datum Execution::readAny(const std::any &value) const {
    if (auto *s{std::any_cast<std::string>(&value)}) {
        return string(*s);
    }
    if (auto *i{std::any_cast<int>(&value)}) {
        return integer(*i);
    }
    if (auto *size{std::any_cast<std::size_t>(&value)}) {
        if (*size > static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max())) {
            throw std::overflow_error("Property too large");
        }
        return integer(static_cast<std::int64_t>(*size));
    }
    if (auto *b{std::any_cast<bool>(&value)}) {
        return boolean(*b);
    }
    if (auto *f{std::any_cast<double>(&value)}) {
        return make("float", Raw::floating(*f));
    }
    if (auto *names{std::any_cast<std::vector<std::string>>(&value)}) {
        return strings(*names);
    }
    if (auto *fields{std::any_cast<Fields>(&value)}) {
        std::vector<std::string> names{};
        for (auto &[name, type] : *fields) {
            names.push_back(name);
        }
        return strings(names);
    }
    throw std::invalid_argument("Unsupported reflected property type");
}

Datum Execution::property(Datum object, const std::string &key) {
    auto &m{object.meta};
    if (m.kind == "feature") {
        require("features");
        auto result{readAny(LanguageReflection(history).get(m.version, m.key, key))};
        result.meta = m;
        result.meta.kind = "property";
        result.meta.property = key;
        return result;
    }
    if (m.kind == "binding") {
        auto binding{object.target.lock()};
        auto value{read(binding)};
        if (key == "type") {
            return string(value.type.name);
        }
        if (key == "revision") {
            return string(qualified(value.type));
        }
        if (key == "constant") {
            return boolean(binding->constant);
        }
        if (key == "value") {
            return value;
        }
        return member(value, key);
    }
    return member(object, key);
}

Datum Execution::member(Datum object, const std::string &key) {
    auto m{object.meta};
    if (m.kind == "language" && !object.place.expired()) {
        m.branch = object.place;
        m.live = false;
    }
    if (m.kind == "language") {
        if (key == "version" || key == "id") {
            return integer(m.version);
        }
        if (key == "types" || key == "type" || key == "features" || key == "operators" || key == "functions" ||
            key == "grammar" || key == "conversions" || key == "syntax") {
            require("features");
            object.place.reset();
            object.meta = m;
            object.meta.kind = key == "type" ? "types" : key;
            return object;
        }
    }
    if (m.kind == "language" || m.kind == "types" || m.kind == "features" || m.kind == "operators") {
        require("features");
        history.resolve(m.version, key);
        auto result{handle("feature", m.version, key, m.live)};
        result.meta.branch = m.branch;
        return result;
    }
    if (m.kind == "feature" || m.kind == "binding") {
        require("property");
        return property(object, key);
    }
    for (auto &[name, field] : object.fields) {
        if (name == key) {
            return read(field);
        }
    }
    if (key == "length" &&
        (object.type.name.ends_with("[]") || object.type.name == "list" || object.type.name == "string")) {
        return callName("len", {object});
    }
    throw std::invalid_argument("Unknown property " + key);
}

void Execution::publish(const Handle &handle, VersionId id) {
    if (handle.live) {
        machine.active = id;
    } else if (auto branch{handle.branch.lock()}) {
        auto value{branch->value};
        value.meta.version = id;
        value.raw = Raw::integer64(id);
        branch->store(std::move(value));
    }
}

} // namespace qilarium::language::detail
