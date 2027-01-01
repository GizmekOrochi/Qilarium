/**
 * @file Types.cpp
 * @brief Resolve short names in a pinned revision and enforce checked conversions.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

#include <charconv>
#include <cmath>

namespace qilarium::language::detail {
bool Execution::known(Text name) const {
    return rules.knowsType(name);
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
    auto key{std::make_pair(id, name)};
    if (auto it{machine.revisions.find(key)}; it != machine.revisions.end()) {
        return it->second;
    }
    auto snapshot{id == version ? nullptr : history.prepare(id)};
    const auto &context{snapshot ? snapshot->rules() : rules};
    const auto &registry{context.types()};
    const auto &e{context.engine()};
    if (e.hasCapability("user.alias." + name)) {
        auto result{type(option<std::string>(*e.feature(name), "target"), id)};
        machine.revisions.emplace(key, result);
        return result;
    }
    if (auto alias{registry.aliasTarget(assets::types::TypeId{name})}) {
        auto result{type(alias->name, id)};
        machine.revisions.emplace(key, result);
        return result;
    }
    Type result{};
    if (name.ends_with('*') || name.ends_with("[]")) {
        bool pointer{name.ends_with('*')};
        auto base{type(name.substr(0, name.size() - (pointer ? 1 : 2)), id)};
        auto containerRevision{history.revision(id, pointer ? "pointer" : "array")};
        result = {std::max(base.introducedIn, containerRevision.introducedIn), base.definition,
                  base.name + (pointer ? "*" : "[]"), pointer ? TypeKind::Pointer : TypeKind::Array};
    } else if (auto kind{context.kind(name)}; kind != TypeKind::Nominal) {
        if (kind == TypeKind::Inferred) {
            throw std::invalid_argument("An inferred type requires a value");
        }
        result = history.revision(id, context.provider(kind));
        result.name = name;
        result.kind = kind;
    } else {
        if (!context.knowsType(name)) {
            throw std::invalid_argument("Unknown type " + name);
        }
        result = history.revision(id, name);
    }
    if (machine.revisions.size() > 4096) {
        machine.revisions.clear();
    }
    machine.revisions.emplace(key, result);
    return result;
}

ScalarInfo Execution::scalar(const Type &target) const {
    using namespace assets::types;
    if (target.kind != TypeKind::Nominal) {
        return {};
    }
    if (auto found{machine.scalarInfo.find(target)}; found != machine.scalarInfo.end()) {
        return found->second;
    }
    const auto remember = [&](ScalarInfo info) {
        if (machine.scalarInfo.size() >= 4096) {
            machine.scalarInfo.clear();
        }
        machine.scalarInfo.emplace(target, info);
        return info;
    };
    auto snapshot{target.introducedIn == version ? nullptr : history.prepare(target.introducedIn)};
    const auto &registry{snapshot ? snapshot->rules().types() : rules.types()};
    auto primitive{registry.findPrimitive(TypeId{target.definition})};
    if (!primitive) {
        return {};
    }
    auto info{scalarInfo(*primitive)};
    if (StorageController::requiresEncoding(*primitive)) {
        info.customStorage = history.prepare(target.introducedIn);
    }
    return remember(std::move(info));
}

Datum Execution::scalarValue(const Type &target, Raw value) const {
    Datum result{target};
    result.setScalar(std::move(value), scalar(target));
    return result;
}

Datum Execution::make(std::string name, Raw value) const {
    return scalarValue(type(std::move(name)), std::move(value));
}

Datum Execution::number(std::int64_t n, const Type &target) const {
    return scalarValue(target, Raw::integer64(n));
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
        return make(rules.role(TypeRole::Real), raw);
    }
    if (std::holds_alternative<std::string>(data)) {
        return make(rules.role(TypeRole::Text), raw);
    }
    if (std::holds_alternative<std::monostate>(data)) {
        return {};
    }
    return make(rules.role(TypeRole::Handle), raw);
}

assets::types::TypeId Execution::semanticId(const Type &target, VersionId revision) const {
    // Wrappers and historical types must never collide with their current element type.
    auto snapshot{revision == version ? nullptr : history.prepare(revision)};
    const auto &context{snapshot ? snapshot->rules() : rules};
    if (target.kind == TypeKind::Nominal && context.types().hasType(target.name) &&
        type(target.name, revision) == target) {
        return assets::types::TypeId{target.name};
    }
    return assets::types::TypeId{qualified(target)};
}

Datum Execution::convert(Datum value, const Type &target, bool explicitCast, std::optional<VersionId> origin) {
    auto &name{target.name};
    auto &from{value.type.name};
    const auto toInfo{scalar(target)};
    const auto fromInfo{scalar(value.type)};
    if (target == value.type) {
        return value;
    }
    if (target.kind == TypeKind::Pointer && value.type.kind == TypeKind::Null) {
        return {target};
    }
    const auto revision{origin.value_or(version)};
    auto snapshot{revision == version ? nullptr : history.prepare(revision)};
    const auto &registry{snapshot ? snapshot->rules().types() : rules.types()};
    auto sourceId{semanticId(value.type, revision)}, targetId{semanticId(target, revision)};
    auto edge{registry.resolveConversion(sourceId, targetId)};
    if (!edge && from == name) {
        throw std::invalid_argument(
            "Missing direct conversion from " + qualified(value.type) + " to " + qualified(target));
    }
    if (edge) {
        if (!explicitCast && !edge->isImplicit()) {
            throw std::invalid_argument("Cannot convert " + qualified(value.type) + " to " + qualified(target) +
                                        " implicitly. Explicit cast required");
        }
        if (edge->kind == assets::types::ConversionKind::Bitcast) {
            return fromBits(target, bitString(value.physical()));
        }
        if (auto codec{edge->extensions.get<features::Codec>()}) {
            if (from == codec->source) {
                auto pattern{callName(codec->encode, {value}, revision)};
                return fromBits(target, str(pattern));
            }
            auto decoded{callName(codec->decode, {string(bitString(value.physical()))}, revision, &target)};
            if (decoded.type != target) {
                throw std::invalid_argument("Decoder returned an incompatible type");
            }
            return decoded;
        }
        auto fn{edge->extensions.get<features::Handler>()};
        if (fn && !fn->name.empty()) {
            auto result{callName(fn->name, {value}, revision, &target)};
            if (result.type != target) {
                throw std::invalid_argument("Conversion returned an incompatible type");
            }
            return result;
        }
    }
    if (explicitCast && toInfo.format == ScalarFormat::Text) {
        return scalarValue(target, Raw::string(value.exportValue().toString()));
    }
    // A previous revision may no longer be present in this registry. Its own
    // scalar descriptor remains authoritative for cross-name numeric casts.
    const bool historical{sourceId.name != from || targetId.name != name};
    if ((edge || historical || !rules.engine().hasFeature("cast")) && toInfo.numeric() && fromInfo.numeric()) {
        if (toInfo.format == ScalarFormat::Boolean) {
            return scalarValue(target, Raw::boolean(value.truth()));
        }
        if (toInfo.real()) {
            return scalarValue(target, Raw::floating(fromInfo.format == ScalarFormat::Boolean ? value.truth() : value.transport().asFloat()));
        }
        if (fromInfo.real()) {
            auto n{value.transport().asFloat()};
            if (!std::isfinite(n) || n < -0x1p63 || n >= 0x1p63) {
                throw std::overflow_error("Invalid integer cast");
            }
            return number(static_cast<std::int64_t>(n), target);
        }
        return number(fromInfo.format == ScalarFormat::Boolean ? value.truth() : value.transport().asInt64(), target);
    }
    throw std::invalid_argument("Cannot convert " + qualified(value.type) + " to " + qualified(target));
}

Datum Execution::initialize(const Type &target, const std::optional<Datum> &init, std::size_t length) {
    auto &name{target.name};
    if (target.kind == TypeKind::Void) {
        throw std::invalid_argument("A variable cannot be void");
    }
    if (init && init->type.kind != TypeKind::List) {
        if (length && length != init->fields.size()) {
            throw std::invalid_argument("Array length mismatch");
        }
        return convert(*init, target).copy();
    }
    Datum value{target};
    auto prepared{target.introducedIn == version ? nullptr : history.prepare(target.introducedIn)};
    const auto &targetRules{prepared ? prepared->rules() : rules};
    const auto *definition{target.kind != TypeKind::Nominal ? nullptr :
                           targetRules.types().findType(assets::types::TypeId{target.definition})};
    const auto *composition{definition ? definition->capabilities.get<assets::types::CompositionCapability>() : nullptr};
    if (target.kind == TypeKind::Array || composition) {
        Fields layout{};
        if (target.kind == TypeKind::Array) {
            if (!length && init) {
                length = init->fields.size();
            }
            if (!length || length > 1000000) {
                throw std::invalid_argument("Invalid array length");
            }
            layout.resize(length, {"", name.substr(0, name.size() - 2)});
        } else {
            // Standard source declarations preserve pointee names; other compositions
            // are read directly from the registered type capability.
            if (targetRules.engine().hasCapability("user.struct." + name)) {
                layout = option<Fields>(*history.resolve(target.introducedIn, name).definition, "fields");
            } else {
                for (const auto &component : composition->components(*definition)) {
                    layout.emplace_back(component.name, component.type.name);
                }
            }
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
        if (composition && targetRules.types().findPrimitive(definition->id)) {
            const auto schema{targetRules.layouts().compute(definition->id)};
            value.scalar = scalar(target);
            if (value.scalar.bits != schema.bitSize || schema.components.size() != value.fields.size()) {
                throw std::invalid_argument("Invalid primitive composition layout");
            }
            value.storage = std::make_shared<assets::types::BitStorage>(schema.bitSize);
            for (const auto &part : schema.components) {
                auto &child{value.fields.at(part.componentIndex).second->value};
                if (!child.storage || child.scalar.bits != part.bitSize) {
                    throw std::invalid_argument("Incompatible primitive component");
                }
                assets::types::BitAddress offset{part.bitOffset};
                value.storage->storeBits(offset, child.physical());
                child.attach(value.storage, offset);
            }
        }
        return value;
    }
    if (init) {
        if (init->fields.size() != 1) {
            throw std::invalid_argument("Expected a single initializer");
        }
        return convert(init->fields.front().second->value, target);
    }
    auto info{scalar(target)};
    if (info.integral()) {
        return number(0, target);
    }
    if (info.real()) {
        return scalarValue(target, Raw::floating(0));
    }
    if (info.format == ScalarFormat::Text) {
        return scalarValue(target, Raw::string(""));
    }
    if (info.format == ScalarFormat::Boolean) {
        return scalarValue(target, Raw::boolean(false));
    }
    if (info.bits && !targetRules.isRole(TypeRole::Handle, name) && !targetRules.isRole(TypeRole::Pointer, name)) {
        value.scalar = info;
        value.storage = std::make_shared<assets::types::BitStorage>(info.bits);
    } else if (target.kind != TypeKind::Pointer) {
        value.managed = Raw::integer(0);
    }
    return value;
}

} // namespace qilarium::language::detail
