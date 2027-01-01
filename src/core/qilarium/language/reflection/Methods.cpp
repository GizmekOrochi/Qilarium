/**
 * @file Methods.cpp
 * @brief Language-qualified calls and the user-facing get/set protocol.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

namespace qilarium::language::detail {
namespace {

VersionId versionOf(const Datum &item) {
    if (item.meta.kind == "language") {
        return item.meta.version;
    }
    if (!item.scalar.integral() || item.transport().asInt64() < 0) {
        throw std::invalid_argument("Expected version");
    }
    return static_cast<VersionId>(item.transport().asInt64());
}

} // namespace

Datum Execution::method(Datum object, const std::string &key, const Values &args) {
    auto &m{object.meta};
    if (m.kind == "language" && !object.place.expired()) {
        m.branch = object.place;
        m.live = false;
    }
    if (m.kind == "functions") {
        return callName(key, args, m.version);
    }
    if (m.kind == "operators" && (key == "assign" || key == "add" || key == "subtract") && args.size() == 2 &&
        (key != "add" || args[0].scalar.format != ScalarFormat::Text)) {
        require("historical");
        if (key == "assign") {
            auto f{history.resolve(m.version, "assignment")};
            if (!option<bool>(*f.definition, "enabled")) {
                throw std::invalid_argument("Assignment disabled");
            }
            return write(args[0], args[1], true);
        }
        history.resolve(m.version, "arithmetic");
        return binary(key == "add" ? "+" : "-", args[0], args[1], m.version);
    }
    if (m.kind == "reflect") {
        if (args.empty()) {
            throw std::invalid_argument("Expected variable");
        }
        auto target{args[0].scalar.format == ScalarFormat::Text ? read(store.find(str(args[0]))) : args[0]};
        if (key == "type") {
            return string(qualified(target.type));
        }
        if (key == "get" && args.size() == 1) {
            return target;
        }
        if (key == "set" && args.size() == 2) {
            require("set");
            return write(target, args[1]);
        }
        return method(callName("reflect", {target}), key, Values(args.begin() + 1, args.end()));
    }
    if (m.kind == "language") {
        if (key == "current") {
            arity(args, 0);
            return object;
        }
        if (key == "fork") {
            arity(args, 0);
            return handle("language", history.fork(m.version, {}));
        }
        if (key == "merge") {
            arity(args, 2);
            return handle("language", history.merge(versionOf(args[0]), versionOf(args[1])));
        }
        if (key == "activate" || key == "at") {
            arity(args, 1);
            auto id{versionOf(args[0])};
            history.get(id);
            if (key == "activate") {
                machine.active = id;
            }
            return handle("language", id);
        }
        if (key == "interpret") {
            require("interpret");
            arity(args, 1);
            auto source{std::make_shared<const source::Source>("<interpret>", "<interpret>", str(args[0]))};
            Guard active{machine.active, m.version};
            Scope scope{store};
            try {
                return sequence({source, 0, source->text.size()}).copy();
            } catch (const Returned &result) {
                return result.value;
            }
        }
        if (key == "type" || key == "feature") {
            arity(args, 1);
            if (key == "type") {
                object.meta.kind = "types";
            }
            return member(object, str(args[0]));
        }
    }
    if (key == "get") {
        require("get");
        if (args.empty()) {
            if (m.kind == "feature") {
                return strings(LanguageReflection(history).get(m.version, m.key));
            }
            std::vector<std::string> keys{};
            if (m.kind == "features" || m.kind == "types" || m.kind == "language") {
                auto definition{history.resolve(m.version)};
                auto prepared{history.prepare(m.version)};
                for (auto &[id, feature] : definition.features()) {
                    if (m.kind != "types" || prepared->rules().knowsType(id)) {
                        keys.push_back(id);
                    }
                }
            } else {
                if (m.kind == "binding") {
                    keys = {"type", "revision", "constant", "value"};
                    object = read(object.target.lock());
                }
                for (auto &field : object.fields) {
                    keys.push_back(field.first);
                }
            }
            return strings(keys);
        }
        arity(args, 1);
        return property(object, str(args[0]));
    }
    if (key == "set") {
        require("set");
        arity(args, 2);
        auto name{str(args[0])};
        if (m.kind == "binding" && (name == "type" || name == "revision" || name == "constant")) {
            throw std::invalid_argument("Read-only program property");
        }
        return write(property(object, name), args[1]);
    }
    if (m.kind == "language" || m.kind == "grammar" || m.kind == "operators" || m.kind == "features" ||
        m.kind == "syntax" || m.kind == "conversions" || m.kind == "types") {
        return extend(object, key, args);
    }
    if (m.kind == "feature" && key == "fromBits") {
        require("cast");
        arity(args, 1);
        return fromBits(type(m.key, m.version), str(args.front()));
    }
    if (m.kind == "feature" && key == "cast") {
        require("cast");
        arity(args, 1);
        return convert(args[0], type(m.key, m.version), true, m.version);
    }
    throw std::invalid_argument("Unknown method " + key);
}

} // namespace qilarium::language::detail
