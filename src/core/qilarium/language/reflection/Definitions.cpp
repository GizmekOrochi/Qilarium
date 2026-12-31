/**
 * @file Definitions.cpp
 * @brief Turn language-level extensions into ordinary immutable feature deltas.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

namespace qilarium::language::detail {

Datum Execution::extend(Datum object, const std::string &method, const Values &args) {
    require("define");
    if (args.empty()) {
        throw std::invalid_argument("Missing definition name");
    }
    auto &owner{object.meta};
    if (auto branch{owner.branch.lock()}; branch && branch->constant) {
        throw std::invalid_argument("Cannot edit a constant language handle");
    }
    auto &group{owner.kind};
    auto name{str(args[0])};
    if (name.empty()) {
        throw std::invalid_argument("Empty definition name");
    }
    auto base{history.prepare(owner.version)};
    auto &language{base->rules().engine()};
    auto handler{[&](const Datum &argument) {
        auto function{argument.type.name == "function" ? argument.raw.toString() : str(argument)};
        if (!store.lookup(function, owner.version, history) && !store.lookup(function, version, history)) {
            throw std::invalid_argument("Unknown handler " + function);
        }
        return function;
    }};
    auto install{[&](Feature feature, bool replace = false) {
        auto id{feature.definition->name()};
        if (!replace && language.hasFeature(id)) {
            throw std::invalid_argument("Duplicate feature " + id);
        }
        auto revision{history.fork(owner.version, {{id, std::move(feature)}})};
        publish(owner, revision);
        return handle("language", revision);
    }};
    if (method == "remove") {
        arity(args, 1);
        auto id{group == "operators" ? "operator." + name : name};
        auto revision{history.fork(owner.version, {{id, std::nullopt}})};
        publish(owner, revision);
        return handle("language", revision);
    }
    if ((group == "grammar" || group == "syntax") && (method == "add" || method == "alias")) {
        require("syntax");
        if (args.size() > 2) {
            throw std::invalid_argument("Expected a keyword and optional action");
        }
        auto action{args.size() == 1 ? name : str(args[1])};
        Dependencies deps{"syntax", "scope"};
        if (action == "unless") {
            deps.push_back("if");
        } else if (action != "repeat") {
            if (base->rules().action(action).empty()) {
                action = "call." + handler(args.back());
            } else {
                action = base->rules().action(action);
                deps.push_back(action);
            }
        }
        return install(keyword(name, name, std::move(deps), action));
    }
    if (method == "infix" || (group == "operators" && method == "add" && args.size() == 3)) {
        require("syntax");
        arity(args, 3);
        if (name.find_first_not_of("+-*/%&|^~!<>=?@:$") != std::string::npos) {
            throw std::invalid_argument("Invalid infix spelling");
        }
        auto priority{args[1].raw.asInt()};
        return install(contribution(
            "operator." + name,
            {"syntax", "call"},
            [name](BuildContext &c, const Descriptor &d) { infix(c.engine(), name, option<int>(d, "precedence")); },
            {{"handler", handler(args[2])}, {"precedence", priority}}));
    }
    if (group == "operators" && method == "replace") {
        arity(args, 2);
        if (name == "=" && args[1].type.name == "bool") {
            auto id{LanguageReflection(history).set(owner.version, "assignment", "enabled", args[1].truth())};
            publish(owner, id);
            return handle("language", id);
        }
        auto id{"operator." + name};
        if (language.hasFeature(id)) {
            auto revision{LanguageReflection(history).set(owner.version, id, "handler", handler(args[1]))};
            publish(owner, revision);
            return handle("language", revision);
        }
        return install(contribution(id, {"call"}, {}, {{"handler", handler(args[1])}}));
    }
    if (group == "operators" && method == "add") {
        arity(args, 4);
        auto a{qualified(type(str(args[1]), owner.version))};
        auto b{qualified(type(str(args[2]), owner.version))};
        return install(
            contribution("operator." + name + "." + a + "." + b, {"call"}, {}, {{"handler", handler(args[3])}}));
    }
    if ((group == "conversions" && method == "add") || method == "conversion") {
        require("conversion");
        if (args.size() != 2 && args.size() != 3) {
            throw std::invalid_argument("Expected source, destination and optional handler");
        }
        auto a{type(name, owner.version)};
        auto b{type(str(args[1]), owner.version)};
        if (a == b) {
            throw std::invalid_argument("Redundant conversion");
        }
        auto id{"cast." + qualified(a) + "." + qualified(b)};
        return install(
            contribution(id, {"conversion"}, {}, {{"handler", args.size() == 3 ? handler(args[2]) : std::string{}}}));
    }
    if (group == "types" && (method == "define" || method == "add")) {
        require("typedef");
        arity(args, 2);
        auto target{type(str(args[1]), owner.version)};
        auto descriptor{std::make_shared<Config>(name, Options{{"target", target.name}})};
        descriptor->provides("user.type." + name).provides("user.alias." + name);
        return install({descriptor, {"typedef", target.definition}, [](BuildContext &c, const Descriptor &d) {
                            c.types().registerAlias(d.name(), assets::types::TypeId{option<std::string>(d, "target")});
                        }});
    }
    if (group == "features" && (method == "define" || method == "add")) {
        if (args.size() % 2 == 0) {
            throw std::invalid_argument("Expected property/value pairs");
        }
        Options props{};
        for (std::size_t n{1}; n < args.size(); n += 2) {
            props.emplace_back(
                str(args[n]), std::visit([](const auto &v) -> std::any { return v; }, args[n + 1].raw.data()));
        }
        return install(contribution(name, {}, {}, std::move(props)));
    }
    throw std::invalid_argument("Unsupported definition " + group + "." + method);
}

} // namespace qilarium::language::detail
