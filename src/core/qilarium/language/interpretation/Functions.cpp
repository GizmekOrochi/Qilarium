/**
 * @file Functions.cpp
 * @brief Resolve a function's source historically and interpret it in the caller's dialect.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

namespace qilarium::language::detail {

Datum Execution::invoke(Function function, const Values &args) {
    arity(args, function.parameters.size());
    if (store.frames.size() > 96) {
        throw std::runtime_error("Function recursion limit");
    }
    Scope locals{store, true};
    Guard module{store.activeModule, function.module};
    Guard loops{machine.loops, std::size_t{0}};
    Guard switches{machine.switches, std::size_t{0}};
    for (std::size_t i{}; i < args.size(); ++i) {
        auto &[name, declared]{function.parameters[i]};
        store.bind(name, rules.kind(declared) == TypeKind::Inferred ? args[i] : convert(args[i], type(declared)));
    }
    try {
        sequence(function.body);
    } catch (const Returned &result) {
        if (rules.kind(function.result) == TypeKind::Inferred) {
            return result.value;
        }
        return convert(result.value, type(function.result));
    }
    if (rules.kind(function.result) != TypeKind::Void) {
        throw std::invalid_argument("Non-void function finished without a return value");
    }
    return {};
}

Datum Execution::call(const Expr &expr) {
    auto &target{expr->children.front()};
    std::optional<Datum> object{};
    if (target->form == Form::Member) {
        object = evaluate(target->children.front());
        if (target->value == "->") {
            object = read(object->target.lock());
        }
    }
    Values args{};
    for (std::size_t i{1}; i < expr->children.size(); ++i) {
        args.push_back(evaluate(expr->children[i]));
    }
    if (object) {
        return method(*object, target->name, args);
    }
    if (target->form == Form::Name && !store.find(target->name)) {
        return callName(target->name, args);
    }
    auto callable{evaluate(target)};
    if (callable.type.kind != TypeKind::Function) {
        throw std::invalid_argument("Expected callable value");
    }
    return callName(callable.transport().toString(), args);
}

Datum Execution::callName(const std::string &name, const Values &args, std::optional<VersionId> origin,
                          const Type *nativeResult) {
    if (name == "main") {
        machine.pendingMain = false;
    }
    if (auto function{store.lookup(name, origin.value_or(version), history)}) {
        return invoke(*function, args);
    }
    if (known(name) && rules.kind(name) != TypeKind::Inferred) {
        require("cast");
        arity(args, 1);
        return convert(args[0], type(name, origin), true);
    }
    const auto &functions{rules.essentials().functionRegistry()};
    if (functions.hasNative(name)) {
        ast::NodeList nodes{};
        for (auto &arg : args) {
            auto n{ast::Node::make("LanguageArgument")};
            n->metadata().set("value", arg.exportValue());
            nodes.push_back(std::move(n));
        }
        auto raw{functions.getNative(name)(nodes, runtime)};
        // The native ABI has no nominal identity. Restore the signature before
        // applying any default literal role, including its narrower range.
        if (nativeResult) {
            auto info{scalar(*nativeResult)};
            if (info.numeric() || info.format == ScalarFormat::Text) {
                if (info.format == ScalarFormat::Text && !std::holds_alternative<std::string>(raw.data())) {
                    throw std::invalid_argument("Native handler returned an incompatible type");
                }
                return scalarValue(*nativeResult, std::move(raw));
            }
            if (info.bits && std::holds_alternative<std::string>(raw.data())) {
                return fromBits(*nativeResult, raw.toString());
            }
        }
        return fromRaw(std::move(raw));
    }
    if (name == "input") {
        arity(args, 0);
        std::string line{};
        if (!std::getline(*machine.input, line)) {
            throw std::runtime_error("End of input");
        }
        if (line == "true" || line == "1") {
            return boolean(true);
        }
        if (line == "false" || line == "0") {
            return boolean(false);
        }
        return string(line);
    }
    if (name == "print" || name == "println") {
        bool first{true};
        for (auto &arg : args) {
            if (!first) {
                *machine.output << ' ';
            }
            if (scalar(arg.type).format == ScalarFormat::Character) {
                *machine.output << static_cast<char>(arg.transport().asInt());
            } else {
                *machine.output << arg.exportValue().toString();
            }
            first = false;
        }
        *machine.output << '\n';
        return {};
    }
    if (name == "len") {
        arity(args, 1);
        return integer(scalar(args[0].type).format == ScalarFormat::Text ? str(args[0]).size() : args[0].fields.size());
    }
    if (name == "sizeof") {
        arity(args, 1);
        auto &item{args[0]};
        auto key{item.meta.kind == "feature" ? item.meta.key : item.type.definition};
        auto id{item.meta.kind == "feature" ? item.meta.version : item.type.introducedIn};
        if (item.type.kind == TypeKind::Pointer) {
            key = rules.role(TypeRole::Pointer);
        }
        auto prepared{history.prepare(id)};
        auto width{prepared->rules().layouts().compute(assets::types::TypeId{key}).sizeBytes()};
        return integer(static_cast<std::int64_t>(width * (item.type.kind == TypeKind::Array ? item.fields.size() : 1)));
    }
    if (name == "reflect") {
        require("reflect");
        arity(args, 1);
        if (args[0].place.expired()) {
            throw std::invalid_argument("Reflection requires a binding");
        }
        auto result{handle("binding", version)};
        result.target = args[0].place;
        return result;
    }
    if (name == "get" || name == "set") {
        if (args.empty()) {
            throw std::invalid_argument("Expected a target");
        }
        auto first{args.front()};
        if (first.meta.kind.empty()) {
            first = callName("reflect", {first});
        }
        return method(first, name, Values(args.begin() + 1, args.end()));
    }
    if (name == "merge" || name == "interpret" || name == "fork") {
        return method(handle("language", machine.active, "", true), name, args);
    }
    throw std::invalid_argument("Unknown function " + name);
}

} // namespace qilarium::language::detail
