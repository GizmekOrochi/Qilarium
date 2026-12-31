/**
 * @file Types.cpp
 * @brief Resolve short names in a pinned revision and enforce checked conversions.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

#include <charconv>
#include <cmath>

namespace qilarium::language::detail {
namespace {

std::string normalize(std::string name) {
    if (name == "double") {
        return "float";
    }
    if (name == "Language" || name == "Feature" || name == "Handle") {
        return "handle";
    }
    return name;
}

bool numeric(const std::string &n) {
    return n == "int" || n == "char" || n == "float" || n == "bool";
}

} // namespace

bool Execution::known(Text name) const {
    if (name == "auto") {
        return engine.hasFeature("variable");
    }
    if (name == "Language" || name == "Feature") {
        return engine.hasFeature("language");
    }
    auto id{normalize(std::string(name))};
    return rules.types().hasPrimitive(id) || (id == "void" && engine.hasFeature(id)) ||
           (id == "function" && engine.hasFeature("functionType")) || engine.hasCapability("user.type." + id);
}

std::string Execution::typeName(Text &input) const {
    std::string name{word(input)};
    if (name == "struct" || name == "enum") {
        name = word(input);
    }
    if (name.size() > 1 && name[0] == 'V' && input.starts_with("::")) {
        require("historical");
        name += "::" + std::string(historicalType(input));
    } else if (!known(name)) {
        throw std::invalid_argument("Unknown type " + name);
    }
    while (input.starts_with('*')) {
        require("pointer");
        name += '*';
        input = clean(input.substr(1));
    }
    return name;
}

Type Execution::type(std::string name, std::optional<VersionId> revision) const {
    VersionId id{revision.value_or(version)};
    if (auto end{name.find("::")}; end != std::string::npos && name.starts_with('V')) {
        auto [p, ec]{std::from_chars(name.data() + 1, name.data() + end, id)};
        if (ec != std::errc{} || p != name.data() + end) {
            throw std::invalid_argument("Invalid version " + name);
        }
        name.erase(0, end + 2);
    }
    name = normalize(name);
    auto key{std::make_pair(id, name)};
    if (auto it{machine.revisions.find(key)}; it != machine.revisions.end()) {
        return it->second;
    }
    Type result{};
    if (name.ends_with('*') || name.ends_with("[]")) {
        bool pointer{name.ends_with('*')};
        auto base{type(name.substr(0, name.size() - (pointer ? 1 : 2)), id)};
        auto containerRevision{history.revision(id, pointer ? "pointer" : "array")};
        result = {std::max(base.introducedIn, containerRevision.introducedIn), base.definition, name};
    } else if (name == "list" || name == "null" || name == "void") {
        result = {0, name, name};
    } else {
        auto prepared{id == version ? nullptr : history.prepare(id)};
        const auto &e{prepared ? prepared->rules().engine() : engine};
        if (e.hasCapability("user.alias." + name)) {
            result = type(option<std::string>(*e.feature(name), "target"), id);
        } else {
            result = history.revision(id, name == "function" ? "functionType" : name);
            result.name = name;
        }
    }
    if (machine.revisions.size() > 4096) {
        machine.revisions.clear();
    }
    machine.revisions.emplace(key, result);
    return result;
}

Datum Execution::make(std::string name, Raw value) const {
    auto revision{type(std::move(name))};
    if (revision.name == "char") {
        return number(value.asInt64(), revision);
    }
    return {revision, std::move(value)};
}

Datum Execution::number(std::int64_t n, const Type &target) const {
    auto def{history.resolve(target.introducedIn, target.definition)};
    auto width{option<std::size_t>(*def.definition, "bits")};
    if (width < 64) {
        auto high{std::int64_t{1} << (width - 1)};
        if (n < -high || n >= high) {
            throw std::overflow_error("Integer overflow for " + qualified(target));
        }
    }
    Datum result{target, Raw::integer64(n)};
    result.width = width;
    return result;
}

Datum Execution::fromRaw(Raw raw) const {
    auto &data{raw.data()};
    if (std::holds_alternative<int>(data) || std::holds_alternative<std::int64_t>(data)) {
        return integer(raw.asInt64());
    }
    if (std::holds_alternative<bool>(data)) {
        return boolean(raw.asBool());
    }
    if (std::holds_alternative<double>(data)) {
        return make("float", raw);
    }
    if (std::holds_alternative<std::string>(data)) {
        return make("string", raw);
    }
    if (std::holds_alternative<std::monostate>(data)) {
        return {};
    }
    return make("handle", raw);
}

Datum Execution::convert(Datum value, const Type &target, bool explicitCast) {
    auto &name{target.name};
    auto &from{value.type.name};
    if (target == value.type) {
        return value;
    }
    if (name.ends_with('*') && from == "null") {
        return {target};
    }
    const auto conversion{"cast." + qualified(value.type) + "." + qualified(target)};
    bool registered{engine.hasFeature(conversion)};
    if (from == name && !registered) {
        throw std::invalid_argument(
            "Missing direct conversion from " + qualified(value.type) + " to " + qualified(target));
    }
    if (registered) {
        auto fn{option<std::string>(*engine.feature(conversion), "handler")};
        if (!fn.empty()) {
            auto result{callName(fn, {value})};
            if (result.type != target) {
                throw std::invalid_argument("Conversion returned an incompatible type");
            }
            return result;
        }
    }
    if (explicitCast && name == "string") {
        return {target, Raw::string(value.exportValue().toString())};
    }
    if (numeric(name) && numeric(from)) {
        if (name == "bool") {
            return {target, Raw::boolean(value.truth())};
        }
        if (name == "float") {
            return {target, Raw::floating(from == "bool" ? value.truth() : value.raw.asFloat())};
        }
        if (from == "float") {
            auto n{value.raw.asFloat()};
            if (!std::isfinite(n) || n < -0x1p63 || n >= 0x1p63) {
                throw std::overflow_error("Invalid integer cast");
            }
            return number(static_cast<std::int64_t>(n), target);
        }
        return number(from == "bool" ? value.truth() : value.raw.asInt64(), target);
    }
    throw std::invalid_argument("Cannot convert " + qualified(value.type) + " to " + qualified(target));
}

Datum Execution::initialize(const Type &target, const std::optional<Datum> &init, std::size_t length) {
    auto &name{target.name};
    if (name == "void") {
        throw std::invalid_argument("A variable cannot be void");
    }
    if (init && init->type.name != "list") {
        if (length && length != init->fields.size()) {
            throw std::invalid_argument("Array length mismatch");
        }
        return convert(*init, target).copy();
    }
    Datum value{target};
    if (name.ends_with("[]") || engine.hasCapability("user.struct." + name)) {
        Fields layout{};
        if (name.ends_with("[]")) {
            if (!length && init) {
                length = init->fields.size();
            }
            if (!length || length > 1000000) {
                throw std::invalid_argument("Invalid array length");
            }
            layout.resize(length, {"", name.substr(0, name.size() - 2)});
        } else {
            layout = option<Fields>(*history.resolve(target.introducedIn, name).definition, "fields");
        }
        if (init && init->fields.size() > layout.size()) {
            throw std::invalid_argument("Too many initializers");
        }
        for (auto &[field, typeName] : layout) {
            std::optional<Datum> child{};
            if (init && value.fields.size() < init->fields.size()) {
                child = init->fields[value.fields.size()].second->value;
            }
            auto next{initialize(type(typeName, target.introducedIn), child)};
            value.fields.emplace_back(field, std::make_shared<Cell>(std::move(next)));
        }
        return value;
    }
    if (init) {
        if (init->fields.size() != 1) {
            throw std::invalid_argument("Expected a single initializer");
        }
        return convert(init->fields.front().second->value, target);
    }
    if (name == "int" || name == "char") {
        return number(0, target);
    }
    if (name == "float") {
        value.raw = Raw::floating(0);
    } else if (name == "string") {
        value.raw = Raw::string("");
    } else if (name == "bool") {
        value.raw = Raw::boolean(false);
    } else if (!name.ends_with('*')) {
        value.raw = Raw::integer(0);
    }
    return value;
}

} // namespace qilarium::language::detail
