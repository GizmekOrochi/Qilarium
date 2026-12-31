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
    case Form::Literal:
        if (op == "int") {
            return integer(parseNumber<std::int64_t>(value));
        }
        if (op == "float") {
            return make("float", Raw::floating(parseNumber<double>(value)));
        }
        if (op == "char") {
            return make("char", Raw::integer(static_cast<signed char>(value.at(0))));
        }
        if (op == "bool") {
            return boolean(value == "true");
        }
        if (op == "string") {
            return string(value);
        }
        return make("null");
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
            return make("function", Raw::string(op));
        }
        if (known(op)) {
            return handle("feature", version, op);
        }
        throw std::invalid_argument("Unknown name " + op);
    case Form::List: {
        auto result{make("list")};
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
        auto n{evaluate(args[1]).raw.asInt64()};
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
        if (array.type.name == "string") {
            const auto text{array.raw.toString()};
            return make("char", Raw::integer(text[checkedIndex(text.size())]));
        }
        if (!array.type.name.ends_with("[]") && array.type.name != "list") {
            throw std::invalid_argument("Expected array");
        }
        return read(array.fields[checkedIndex(array.fields.size())].second);
    }
    case Form::Select:
        return evaluate(args[evaluate(args[0]).truth() ? 1 : 2]);
    case Form::Postfix:
    case Form::Prefix: {
        if (op == "-" && args[0]->form == Form::Literal && args[0]->name == "int") {
            auto magnitude{parseNumber<std::uint64_t>(args[0]->value)};
            if (magnitude > (std::uint64_t{1} << 63)) {
                throw std::overflow_error("Integer overflow");
            }
            if (magnitude == (std::uint64_t{1} << 63)) {
                return integer(std::numeric_limits<std::int64_t>::min());
            }
            return integer(-static_cast<std::int64_t>(magnitude));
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
            auto updated{write(item, binary(op == "++" ? "+" : "-", item, {item.type, Raw::integer(1)}))};
            return expr->form == Form::Postfix ? item.copy() : updated;
        }
        if (op == "!") {
            return boolean(!item.truth());
        }
        if (op == "~") {
            return number(~item.raw.asInt64(), item.type);
        }
        if (op == "-" && item.type.name == "float") {
            return {item.type, Raw::floating(-item.raw.asFloat())};
        }
        if (op == "-") {
            return binary("-", {item.type, Raw::integer(0)}, item);
        }
        if (op == "+" && (item.type.name == "int" || item.type.name == "float")) {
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
        if (engine.hasFeature("operator.=")) {
            value = callName(option<std::string>(*engine.feature("operator.="), "handler"), {target, value});
        }
    }
    if (target.meta.kind == "property") {
        require("set");
        if (auto branch{target.meta.branch.lock()}; branch && branch->constant) {
            throw std::invalid_argument("Cannot edit a constant language handle");
        }
        auto &m{target.meta};
        auto raw{std::visit([](const auto &v) -> std::any { return v; }, value.raw.data())};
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
