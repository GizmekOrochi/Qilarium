/**
 * @file Expressions.cpp
 * @brief Evaluate with explicit sequencing, short-circuiting and checked lvalues.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

#include <charconv>
#include <limits>
#include <sstream>
#include <locale>
#include <cmath>
#include <type_traits>
#include <utility>

namespace qilarium::language::detail {
namespace {

template <class T>
T parseNumber(const std::string &text) {
    T n{};
    if constexpr (std::is_floating_point_v<T>) {
        std::istringstream input{text};
        input.imbue(std::locale::classic());
        input >> std::noskipws >> n;
        if (!input || input.peek() != std::char_traits<char>::eof() || !std::isfinite(n)) {
            throw std::invalid_argument("Invalid number " + text);
        }
    } else {
        auto [end, error]{std::from_chars(text.data(), text.data() + text.size(), n)};
        if (error != std::errc{} || end != text.data() + text.size()) {
            throw std::invalid_argument("Invalid number " + text);
        }
    }
    return n;
}

bool assignment(Text op) {
    return op.ends_with('=') && op != "==" && op != "<=" && op != ">=" && op != "!=";
}

} // namespace

Datum Execution::evaluate(const Expr &expr) {
    const auto &op{expr->name};
    const auto &args{expr->children};
    const auto &value{expr->value};
    switch (expr->form) {
    case Form::Literal: {
        const auto target{type(op)};
        auto info{scalar(target)};
        if (info.format == ScalarFormat::Character) {
            return number(static_cast<signed char>(value.at(0)), target);
        }
        if (info.integral()) {
            return number(parseNumber<std::int64_t>(value), target);
        }
        if (info.real()) {
            return scalarValue(target, Raw::floating(parseNumber<double>(value)));
        }
        if (info.format == ScalarFormat::Boolean) {
            return scalarValue(target, Raw::boolean(value == "true"));
        }
        if (info.format == ScalarFormat::Text) {
            return scalarValue(target, Raw::string(value));
        }
        if (target.kind == TypeKind::Null) {
            return Datum{target};
        }
        throw std::invalid_argument("Literal requires an executable scalar format");
    }
    case Form::Name:
        if (auto cell{store.find(op)}) {
            return read(cell);
        }
        if (op == "language" || op == "lang") {
            require("language");
            return handle("language", machine.active, "", true);
        }
        if (op == "reflect") {
            require("reflect");
            return handle("reflect", version);
        }
        if (op.size() > 1 && op[0] == 'V' && op.find_first_not_of("0123456789", 1) == std::string::npos) {
            require("historical");
            auto id{parseNumber<VersionId>(op.substr(1))};
            history.get(id);
            return handle("language", id);
        }
        if (store.lookup(op, version, history)) {
            return make(rules.spelling(TypeKind::Function), Raw::string(op));
        }
        if (known(op)) {
            return handle("feature", version, engine.hasFeature(op) ? op : type(op).definition);
        }
        throw std::invalid_argument("Unknown name " + op);
    case Form::List: {
        auto result{make(rules.spelling(TypeKind::List))};
        for (auto &child : args) {
            result.fields.emplace_back("", std::make_shared<Cell>(evaluate(child).copy()));
        }
        return result;
    }
    case Form::Call:
        return call(expr);
    case Form::Member: {
        auto object{evaluate(args[0])};
        if (value == "->") {
            object = read(object.target.lock());
        }
        return member(object, op);
    }
    case Form::Cast:
        return convert(evaluate(args.front()), type(op), true);
    case Form::Index: {
        auto array{evaluate(args[0])};
        auto n{evaluate(args[1]).transport().asInt64()};
        if (n < 0) {
            throw std::out_of_range("Negative index");
        }
        // Keep the diagnostic independent of the host standard library.
        const auto checkedIndex{[n](std::size_t length) {
            if (std::cmp_greater_equal(n, length)) {
                throw std::out_of_range(
                    "Index " + std::to_string(n) + " out of bounds for length " + std::to_string(length));
            }
            return static_cast<std::size_t>(n);
        }};
        if (scalar(array.type).format == ScalarFormat::Text) {
            const auto text{array.transport().toString()};
            return make(rules.role(TypeRole::Character), Raw::integer(text[checkedIndex(text.size())]));
        }
        if (array.type.kind != TypeKind::Array && array.type.kind != TypeKind::List) {
            auto snapshot{history.prepare(array.type.introducedIn)};
            auto definition{snapshot->rules().types().findType(assets::types::TypeId{array.type.definition})};
            if (!definition || !definition->capabilities.has<assets::types::CompositionCapability>()) {
                throw std::invalid_argument("Expected array or indexable composition");
            }
        }
        return read(array.fields[checkedIndex(array.fields.size())].second);
    }
    case Form::Select:
        return evaluate(args[evaluate(args[0]).truth() ? 1 : 2]);
    case Form::Postfix:
    case Form::Prefix: {
        if (op == "-" && args[0]->form == Form::Literal && scalar(type(args[0]->name)).format == ScalarFormat::Signed) {
            auto magnitude{parseNumber<std::uint64_t>(args[0]->value)};
            if (magnitude > (std::uint64_t{1} << 63)) {
                throw std::overflow_error("Integer overflow");
            }
            auto width{scalar(type(args[0]->name)).bits};
            if (magnitude == (std::uint64_t{1} << 63)) {
                return number(std::numeric_limits<std::int64_t>::min(), type(args[0]->name));
            }
            if (width && width < 64 && magnitude >= (std::uint64_t{1} << (width - 1))) {
                return number(-static_cast<std::int64_t>(magnitude), type(args[0]->name));
            }
        }
        auto item{evaluate(args[0])};
        if (op == "&") {
            if (item.place.expired()) {
                throw std::invalid_argument("Expected addressable variable");
            }
            Datum ptr{type(qualified(item.type) + "*")};
            ptr.target = item.place;
            return ptr;
        }
        if (op == "*") {
            return read(item.target.lock());
        }
        if (op == "++" || op == "--") {
            auto updated{write(item, binary(op == "++" ? "+" : "-", item, scalar(item.type).real() ? scalarValue(item.type, Raw::floating(1)) : number(1, item.type)))};
            return expr->form == Form::Postfix ? item.copy() : updated;
        }
        Values operands{item};
        std::optional<Type> resolved{};
        if (auto result{overload(op, operands, version, resolved)}) {
            return std::move(*result);
        }
        item = std::move(operands.front());
        if (op == "!") {
            return boolean(!item.truth());
        }
        if (op == "~") {
            auto info{scalar(item.type)};
            if (!info.integral()) {
                throw std::invalid_argument("Invalid unary operator " + op);
            }
            auto n{~item.transport().asInt64()};
            if (info.format == ScalarFormat::Unsigned) {
                n = static_cast<std::int64_t>(static_cast<std::uint64_t>(n) & ((std::uint64_t{1} << info.bits) - 1));
            }
            return number(n, item.type);
        }
        if (op == "-" && scalar(item.type).real()) {
            return scalarValue(item.type, Raw::floating(-item.transport().asFloat()));
        }
        if (op == "-" && item.scalar.integral()) {
            auto n{item.transport().asInt64()};
            if (n == std::numeric_limits<std::int64_t>::min()) {
                throw std::overflow_error("Integer overflow");
            }
            return number(-n, item.type);
        }
        if (op == "+" && scalar(item.type).numeric()) {
            return item.copy();
        }
        throw std::invalid_argument("Invalid unary operator " + op);
    }
    case Form::Binary: {
        auto a{evaluate(args[0])};
        if (op == "&&" && !a.truth()) {
            return boolean(false);
        }
        if (op == "||" && a.truth()) {
            return boolean(true);
        }
        auto b{evaluate(args[1])};
        if (assignment(op)) {
            if (op != "=") {
                b = binary(op.substr(0, op.size() - 1), a, b);
            }
            return write(std::move(a), std::move(b));
        }
        return binary(op, std::move(a), std::move(b));
    }
    }
    throw std::logic_error("Unknown expression form");
}

Datum Execution::write(Datum target, Datum value, bool historical) {
    if (!historical) {
        require("assignment");
        if (!option<bool>(*engine.feature("assignment"), "enabled")) {
            throw std::invalid_argument("Assignment disabled");
        }
        Values operands{target, value};
        std::optional<Type> resultType{};
        if (auto result{overload("=", operands, version, resultType)}) {
            value = std::move(*result);
        }
    }
    if (target.meta.kind == "property") {
        require("set");
        if (auto branch{target.meta.branch.lock()}; branch && branch->constant) {
            throw std::invalid_argument("Cannot edit a constant language handle");
        }
        auto &m{target.meta};
        auto raw{std::visit([](const auto &v) -> std::any { return v; }, value.transport().data())};
        auto id{LanguageReflection(history).set(m.version, m.key, m.property, std::move(raw))};
        publish(m, id);
        return value;
    }
    auto cell{target.place.lock()};
    if (!cell) {
        throw std::invalid_argument("Expected mutable lvalue");
    }
    cell->store(convert(std::move(value), cell->value.type));
    return read(cell);
}

} // namespace qilarium::language::detail
