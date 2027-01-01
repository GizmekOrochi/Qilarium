/**
 * @file Definitions.cpp
 * @brief Turn language-level extensions into ordinary immutable feature deltas.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>
#include <algorithm>
#include <cctype>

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
    auto handler{[&](const Datum &argument, std::size_t count = 0) {
        auto function{argument.type.kind == TypeKind::Function ? argument.transport().toString() : str(argument)};
        auto entry{store.lookup(function, owner.version, history)};
        if (!entry && owner.version != version) {
            entry = store.lookup(function, version, history);
        }
        if (!entry && !base->rules().essentials().functionRegistry().hasNative(function)) {
            throw std::invalid_argument("Unknown handler " + function);
        }
        if (entry && count && entry->parameters.size() != count) {
            throw std::invalid_argument("Wrong handler arity for " + function);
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
        auto priority{args[1].transport().asInt()};
        return install(operatorFallback(name, contribution(
            "operator." + name,
            {"syntax", "call"},
            [name](BuildContext &c, const Descriptor &d) { infix(c.engine(), name, option<int>(d, "precedence")); },
            {{"handler", handler(args[2], 2)}, {"precedence", priority}})));
    }
    if (group == "operators" && method == "replace") {
        arity(args, 2);
        if (name == "=" && args[1].scalar.format == ScalarFormat::Boolean) {
            auto id{LanguageReflection(history).set(owner.version, "assignment", "enabled", args[1].truth())};
            publish(owner, id);
            return handle("language", id);
        }
        auto id{"operator." + name};
        if (language.hasFeature(id)) {
            auto revision{LanguageReflection(history).set(owner.version, id, "handler", handler(args[1], 2))};
            publish(owner, revision);
            return handle("language", revision);
        }
        return install(operatorFallback(name, contribution(id, {"call"}, {}, {{"handler", handler(args[1], 2)}})));
    }
    if (group == "operators" && (method == "add" || method == "addGeneric" ||
                                 method == "addUnary" || method == "addGenericUnary")) {
        bool unary{method.ends_with("Unary")};
        bool generic{method.starts_with("addGeneric")};
        auto count{unary ? 1U : 2U};
        if (unary && name != "+" && name != "-" && name != "~" && name != "!") {
            throw std::invalid_argument("Unsupported unary operator " + name);
        }
        if (args.size() != count + 3 && (generic || args.size() != count + 2)) {
            throw std::invalid_argument("Expected operator, ordered operand types, optional result type and handler");
        }
        auto identity{[&](const Datum &arg) {
            auto spelling{str(arg)};
            auto operand{type(spelling, owner.version)};
            if (generic && (operand.definition != operand.name || spelling.find("::") != std::string::npos)) {
                throw std::invalid_argument("Generic overloads require nominal types");
            }
            return generic ? operand.name : qualified(operand);
        }};
        std::vector<std::string> operands{};
        for (std::size_t n{}; n < count; ++n) {
            operands.push_back(identity(args[n + 1]));
        }
        auto result{args.size() == count + 3 ? identity(args[count + 1]) : std::string{}};
        return install(features::operatorFeature(name, std::move(operands), result, handler(args.back(), count)));
    }
    if (group == "conversions" && method == "bitcast") {
        require("conversion");
        arity(args, 2);
        auto source{type(name, owner.version)};
        auto target{type(str(args[1]), owner.version)};
        if (source == target || !scalar(source).bits || scalar(source).bits != scalar(target).bits ||
            scalar(source).format == ScalarFormat::Text || scalar(target).format == ScalarFormat::Text) {
            throw std::invalid_argument("Bitcast requires distinct types of equal bit width");
        }
        return install(features::conversionFeature(qualified(source), qualified(target), {},
                                                   assets::types::ConversionKind::Bitcast));
    }
    if ((group == "conversions" && (method == "add" || method == "addGeneric")) || method == "conversion") {
        require("conversion");
        if (args.size() < 2 || args.size() > 5) {
            throw std::invalid_argument("Expected source, destination, optional handler, mode and rank");
        }
        auto a{type(name, owner.version)};
        auto b{type(str(args[1]), owner.version)};
        if (a == b) {
            throw std::invalid_argument("Redundant conversion");
        }
        const bool generic{method == "addGeneric"};
        if (generic && (a.definition != a.name || b.definition != b.name || name.find("::") != std::string::npos ||
                        str(args[1]).find("::") != std::string::npos)) {
            throw std::invalid_argument("Generic conversions require nominal types");
        }
        std::string function{};
        if (args.size() >= 3 && (args[2].scalar.format != ScalarFormat::Text || !str(args[2]).empty())) {
            function = handler(args[2], 1);
        }
        if (function.empty() && (!scalar(a).numeric() || !scalar(b).numeric())) {
            throw std::invalid_argument("A non-numeric conversion requires a handler or bitcast");
        }
        auto mode{args.size() >= 4 ? str(args[3]) : "implicit"};
        auto rank{args.size() == 5 ? args[4].transport().asInt64() : 1};
        if ((mode != "implicit" && mode != "explicit") || rank < 1 || rank > 2147483647) {
            throw std::invalid_argument("Invalid conversion mode or rank");
        }
        using assets::types::ConversionKind;
        return install(features::conversionFeature(generic ? a.name : qualified(a), generic ? b.name : qualified(b),
                       std::move(function),
                       mode == "implicit" ? ConversionKind::Implicit : ConversionKind::Explicit,
                       static_cast<std::size_t>(rank)));
    }
    if (group == "types" && (method == "primitive" || method == "packed" || method == "layout" ||
                             method == "codec" || method == "define" || method == "add")) {
        if (!ident(name.front()) || std::isdigit(static_cast<unsigned char>(name.front())) ||
            !std::all_of(name.begin(), name.end(), [](char ch) { return ident(ch); }) ||
            base->rules().knowsType(name) || language.lexer().isKeyword(name) ||
            base->rules().kind(name) != TypeKind::Nominal || name == "lang" ||
            (name.size() > 1 && name[0] == 'V' && name.find_first_not_of("0123456789", 1) == std::string::npos)) {
            throw std::invalid_argument("Invalid or duplicate type " + name);
        }
    }
    auto nominal{[&](const Datum &arg) {
        auto spelling{str(arg)};
        auto target{type(spelling, owner.version)};
        if (target.name != target.definition || spelling.find("::") != std::string::npos) {
            throw std::invalid_argument("Expected an active nominal type");
        }
        return target.definition;
    }};
    if (group == "types" && method == "role") {
        arity(args, 2);
        return install(features::scalarRoleFeature(name, nominal(args[1])), true);
    }
    if (group == "types" && (method == "codec" || method == "layout")) {
        if (args.size() < 6 || args.size() % 3 || (method == "codec" && args.size() != 6)) {
            throw std::invalid_argument("Expected width, alignment and codec or member triples");
        }
        auto width{args[1].transport().asInt64()}, align{args[2].transport().asInt64()};
        if (width <= 0 || width > 1048576 || align <= 0) {
            throw std::invalid_argument("Invalid primitive layout for " + name);
        }
        if (method == "codec") {
            return install(features::codecPrimitiveFeature(name, width, align,
                           {nominal(args[3]), handler(args[4], 1), handler(args[5], 1)}));
        }
        std::vector<features::BitField> fields{};
        for (std::size_t n{3}; n < args.size(); n += 3) {
            auto offset{args[n + 2].transport().asInt64()};
            if (offset < 0 || offset >= width) {
                throw std::invalid_argument("Invalid primitive member offset");
            }
            fields.push_back({str(args[n]), nominal(args[n + 1]), static_cast<std::size_t>(offset)});
        }
        return install(features::layoutPrimitiveFeature(name, width, align, std::move(fields)));
    }
    if (group == "types" && method == "primitive") {
        if (args.size() < 4 || args.size() > 6) {
            throw std::invalid_argument("Expected name, width, alignment, representation, optional fraction and byte order");
        }
        auto bits{args[1].transport().asInt64()}, alignment{args[2].transport().asInt64()};
        if (bits <= 0 || bits > 1048576 || alignment <= 0) {
            throw std::invalid_argument("Invalid primitive layout for " + name);
        }
        auto fraction{args.size() >= 5 ? args[4].transport().asInt64() : 0};
        if (fraction < 0 || fraction > bits) {
            throw std::invalid_argument("Invalid fractional width");
        }
        return install(features::primitiveFeature(name, static_cast<std::size_t>(bits),
                       static_cast<std::size_t>(alignment), str(args[3]), static_cast<std::size_t>(fraction),
                       args.size() == 6 ? str(args[5]) : "native"));
    }
    if (group == "types" && method == "packed") {
        if (args.size() < 3) {
            throw std::invalid_argument("Invalid packed primitive declaration " + name);
        }
        auto component{nominal(args[1])};
        std::vector<std::string> members{};
        for (std::size_t i{2}; i < args.size(); ++i) {
            members.push_back(str(args[i]));
        }
        return install(features::packedPrimitiveFeature(name, component, std::move(members)));
    }
    if (group == "types" && method == "literal") {
        arity(args, 3);
        return install(features::literalSuffixFeature(name, nominal(args[1]), str(args[2])));
    }
    if (group == "types" && (method == "define" || method == "add")) {
        require("typedef");
        arity(args, 2);
        auto target{type(str(args[1]), owner.version)};
        if (target != type(target.name, owner.version)) {
            throw std::invalid_argument("An alias requires an active type");
        }
        auto spelling{str(args[1])};
        return install(features::typeAliasFeature(name, language.hasCapability("user.alias." + spelling)
                                                           ? spelling : target.name));
    }
    if (group == "features" && (method == "define" || method == "add")) {
        if (args.size() % 2 == 0) {
            throw std::invalid_argument("Expected property/value pairs");
        }
        Options props{};
        for (std::size_t n{1}; n < args.size(); n += 2) {
            props.emplace_back(
                str(args[n]), std::visit([](const auto &v) -> std::any { return v; }, args[n + 1].transport().data()));
        }
        return install(contribution(name, {}, {}, std::move(props)));
    }
    throw std::invalid_argument("Unsupported definition " + group + "." + method);
}

} // namespace qilarium::language::detail
