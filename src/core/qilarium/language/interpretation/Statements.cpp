/**
 * @file Statements.cpp
 * @brief Parse one statement header and keep bodies as source ranges.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

#include <algorithm>
#include <limits>
#include <qilarium/assets/types/aggregate/StructType.hpp>

namespace qilarium::language::detail {

Datum Execution::statement(Unit unit) {
    auto input{clean(text(unit))};
    if (input.empty() || input == ";") {
        return {};
    }
    if (input.front() == '{') {
        return block(unit);
    }
    if (ident(input[0]) && !std::isdigit(static_cast<unsigned char>(input[0]))) {
        auto rest{input};
        auto first{word(rest)};
        auto action{rules.action(first)};
        if (action == "return") {
            auto expr{terminated(rest)};
            throw Returned{expr.empty() ? Datum{} : evaluate(expr).copy()};
        }
        if (action == "break") {
            finish(terminated(rest));
            if (!machine.loops && !machine.switches) {
                throw std::invalid_argument("break outside a loop or switch");
            }
            throw Break{};
        }
        if (action == "continue") {
            finish(terminated(rest));
            if (!machine.loops) {
                throw std::invalid_argument("continue outside a loop");
            }
            throw Continue{};
        }
        if (action == "import") {
            importModule(str(evaluate(terminated(rest))));
            return {};
        }
        if (action == "export") {
            return exported(unit, rest);
        }
        if (action == "struct" || action == "enum" || action == "typedef") {
            if (action == "typedef" || rest.find('{') < rest.find('=')) {
                return defineType(action, terminated(rest));
            }
            return declaration(unit, input, false);
        }
        if (action == "const") {
            return declaration(unit, rest, true);
        }
        if (!action.empty()) {
            return control(unit, action, rest);
        }
        bool historical{first.starts_with('V') && rest.starts_with("::")};
        if (historical) {
            auto peek{rest};
            auto kind{historicalType(peek)};
            // V0::types::int.size is an expression. A declaration requires a declarator.
            historical = known(kind) && !peek.empty() && (ident(peek.front()) || peek.front() == '*');
        }
        if ((known(first) && !rest.starts_with('(')) || historical) {
            return declaration(unit, input, false);
        }
    }
    return evaluate(terminated(input));
}

Datum Execution::block(Unit unit, bool scoped) {
    auto input{clean(text(unit))};
    if (input.starts_with('{')) {
        auto body{group(input, '{')};
        finish(input);
        unit = slice(unit, body);
    }
    if (!scoped) {
        return sequence(unit);
    }
    Scope local{store};
    return sequence(unit);
}

Datum Execution::declaration(Unit unit, Text input, bool constant) {
    require("variable");
    auto name{typeName(input)};
    std::string id{word(input)};
    if (known(id) || engine.lexer().isKeyword(id)) {
        throw std::invalid_argument("Reserved name " + id);
    }
    if (input.starts_with('(')) {
        require("function");
        auto header{clean(group(input, '('))};
        Fields parameters{};
        std::set<std::string> seen{};
        if (!header.empty() && header != "void") {
            for (auto param : split(header, ',')) {
                auto paramType{typeName(param)};
                std::string key{word(param)};
                finish(param);
                if (!seen.insert(key).second) {
                    throw std::invalid_argument("Duplicate parameter " + key);
                }
                parameters.emplace_back(key, paramType);
            }
        }
        auto body{group(input, '{')};
        finish(input);
        Function function{name, std::move(parameters), slice(unit, body), version};
        if (!store.scopes.back().functions[id].emplace(version, std::move(function)).second) {
            throw std::invalid_argument("Duplicate function " + id);
        }
        if (id == "main" && store.scopes.size() == 1) {
            machine.pendingMain = true;
        }
        return {};
    }
    input = terminated(input);
    auto declarators{split(input, ',')};
    Datum value{};
    for (std::size_t i{}; i < declarators.size(); ++i) {
        auto part{declarators[i]};
        if (i) {
            id = word(part);
            if (known(id) || engine.lexer().isKeyword(id)) {
                throw std::invalid_argument("Reserved name " + id);
            }
        }
        auto declared{name};
        std::size_t length{};
        if (part.starts_with('[')) {
            require("array");
            auto size{clean(group(part, '['))};
            if (!size.empty()) {
                auto n{evaluate(size).raw.asInt64()};
                if (n <= 0 || n > 1000000) {
                    throw std::invalid_argument("Invalid array length");
                }
                length = static_cast<std::size_t>(n);
            }
            declared += "[]";
        }
        std::optional<Datum> init{};
        if (part.starts_with('=')) {
            init = evaluate(clean(part.substr(1)));
        } else {
            finish(part);
        }
        if ((constant || declared == "auto") && !init) {
            throw std::invalid_argument("Initializer required");
        }
        value = declared == "auto" ? init->copy() : initialize(type(declared), init, length);
        if (value.type.name == "void") {
            throw std::invalid_argument("Cannot store void");
        }
        store.bind(id, value, constant);
    }
    return value;
}

Datum Execution::defineType(const std::string &action, Text tail) {
    Dependencies dependencies{action};
    Options props{};
    std::string id{};
    std::vector<std::pair<std::string, std::int64_t>> enumerators{};
    if (action == "typedef") {
        auto target{typeName(tail)};
        id = word(tail);
        props.emplace_back("target", target);
        dependencies.push_back(
            target.ends_with('*')                          ? std::string("pointer")
            : engine.hasCapability("user.alias." + target) ? target
                                                           : type(target).definition);
    } else {
        id = word(tail);
        auto body{group(tail, '{')};
        std::set<std::string> names{};
        if (action == "struct") {
            Fields fields{};
            for (auto field : split(body, ';')) {
                if (field.empty()) {
                    continue;
                }
                auto fieldType{typeName(field)};
                std::string name{word(field)};
                finish(field);
                if (!names.insert(name).second) {
                    throw std::invalid_argument("Duplicate field " + name);
                }
                fields.emplace_back(name, fieldType);
                auto dep{
                    fieldType.ends_with('*')                          ? std::string("pointer")
                    : engine.hasCapability("user.alias." + fieldType) ? fieldType
                                                                      : type(fieldType).definition};
                if (std::find(dependencies.begin(), dependencies.end(), dep) == dependencies.end()) {
                    dependencies.push_back(dep);
                }
            }
            if (fields.empty()) {
                throw std::invalid_argument("Empty structure");
            }
            props.emplace_back("fields", fields);
        } else {
            std::int64_t next{};
            for (auto item : split(body, ',')) {
                if (item.empty()) {
                    continue;
                }
                std::string name{word(item)};
                if (!names.insert(name).second || store.scopes.back().variables.contains(name)) {
                    throw std::invalid_argument("Duplicate enumerator " + name);
                }
                if (item.starts_with('=')) {
                    next = evaluate(item.substr(1)).raw.asInt64();
                } else {
                    finish(item);
                }
                enumerators.emplace_back(name, next);
                if (next == std::numeric_limits<decltype(next)>::max()) {
                    throw std::overflow_error("Enum overflow");
                }
                ++next;
            }
        }
    }
    finish(tail);
    if (engine.hasFeature(id)) {
        throw std::invalid_argument("Duplicate type " + id);
    }
    auto config{std::make_shared<Config>(id, std::move(props))};
    config->provides("user.type." + id)
        .provides("user." + (action == "typedef" ? std::string("alias") : action) + "." + id);
    Feature feature{config, std::move(dependencies), [action](BuildContext &c, const Descriptor &d) {
                        using assets::types::TypeId;
                        auto &types{c.types()};
                        auto storage{[&](std::string name) {
                            if (name.ends_with('*')) {
                                return std::string("pointer");
                            }
                            if (name == "double") {
                                return std::string("float");
                            }
                            if (name == "Handle" || name == "Language" || name == "Feature") {
                                return std::string("handle");
                            }
                            return name;
                        }};
                        if (action == "struct") {
                            auto layout{assets::types::aggregate::defineStruct(types, d.name())};
                            for (auto &[field, type] : option<Fields>(d, "fields")) {
                                layout.field(field, TypeId{storage(type)});
                            }
                            layout.commit();
                        } else {
                            auto target{action == "enum" ? std::string("int") : option<std::string>(d, "target")};
                            types.registerAlias(d.name(), TypeId{storage(target)});
                        }
                    }};
    machine.active = history.fork(machine.active, {{id, std::move(feature)}});
    for (auto &[key, number] : enumerators) {
        store.bind(key, Datum{type(id, machine.active), Raw::integer64(number)}, true);
    }
    return {};
}

} // namespace qilarium::language::detail
