/**
 * @file Operations.cpp
 * @brief Ordered overloads precede direct conversions. No transitive cast search.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

#include <cmath>
#include <limits>

namespace qilarium::language::detail {
namespace {

template <class T>
bool compare(const std::string &op, const T &a, const T &b) {
    if (op == "==") {
        return a == b;
    }
    if (op == "!=") {
        return a != b;
    }
    if (op == "<") {
        return a < b;
    }
    if (op == ">") {
        return a > b;
    }
    if (op == "<=") {
        return a <= b;
    }
    if (op == ">=") {
        return a >= b;
    }
    throw std::invalid_argument("Unsupported comparison " + op);
}

/**
 * @brief Avoid undefined signed overflow even when the language is configured for 64 bits.
 */
std::int64_t checked(const std::string &op, std::int64_t a, std::int64_t b) {
    constexpr auto lo{std::numeric_limits<std::int64_t>::min()};
    constexpr auto hi{std::numeric_limits<std::int64_t>::max()};
    if (op == "+" && !(b > 0 ? a > hi - b : b < 0 && a < lo - b)) {
        return a + b;
    }
    if (op == "-" && !(b > 0 ? a < lo + b : b < 0 && a > hi + b)) {
        return a - b;
    }
    if (op == "*") {
        if (a == 0 || b == 0) {
            return 0;
        }
        if (a > 0 ? (b > 0 ? a <= hi / b : b >= lo / a) : (b > 0 ? a >= lo / b : a >= hi / b)) {
            return a * b;
        }
    }
    if (op == "/" || op == "%") {
        if (!b) {
            throw std::domain_error("Division by zero");
        }
        if (a == std::numeric_limits<std::int64_t>::min() && b == -1) {
            throw std::overflow_error("Division overflow");
        }
        return op == "/" ? a / b : a % b;
    }
    if (op == "&") {
        return a & b;
    }
    if (op == "|") {
        return a | b;
    }
    if (op == "^") {
        return a ^ b;
    }
    if (op == "<<" || op == ">>") {
        if (b < 0 || b >= 64) {
            throw std::out_of_range("Invalid shift count");
        }
        if (op == ">>") {
            return a >> b;
        }
        if (a < 0 || a > (std::numeric_limits<std::int64_t>::max() >> b)) {
            throw std::overflow_error("Left shift overflow");
        }
        return a << b;
    }
    throw std::overflow_error("Invalid or overflowing integer operation " + op);
}

} // namespace

Datum Execution::binary(const std::string &op, Datum a, Datum b, std::optional<VersionId> origin) {
    auto revision{origin.value_or(version)};
    auto prepared{revision == version ? nullptr : history.prepare(revision)};
    auto &operators{prepared ? prepared->rules().engine() : engine};
    auto custom{"operator." + op};
    auto exact{custom + "." + qualified(a.type) + "." + qualified(b.type)};
    for (auto &id : {exact, custom}) {
        if (operators.hasFeature(id)) {
            auto handler{option<std::string>(*operators.feature(id), "handler")};
            return callName(handler, {a, b}, revision);
        }
    }
    if (a.type != b.type && a.type.name == b.type.name) {
        auto ab{"cast." + qualified(a.type) + "." + qualified(b.type)};
        auto ba{"cast." + qualified(b.type) + "." + qualified(a.type)};
        if (engine.hasFeature(ab)) {
            a = convert(a, b.type);
        } else if (engine.hasFeature(ba)) {
            b = convert(b, a.type);
        } else {
            throw std::invalid_argument("No operator for " + qualified(a.type) + " " + op + " " + qualified(b.type));
        }
    }
    if (op == "&&" || op == "||") {
        return boolean(b.truth());
    }
    bool comparison{op == "==" || op == "!=" || op == "<" || op == ">" || op == "<=" || op == ">="};
    if (a.type.name == "string" && b.type.name == "string") {
        if (op == "+") {
            return string(str(a) + str(b));
        }
        return boolean(compare(op, str(a), str(b)));
    }
    if (a.type.name.ends_with('*') || b.type.name.ends_with('*') || a.type.name == "null" || b.type.name == "null") {
        if ((op != "==" && op != "!=") || (a.type != b.type && a.type.name != "null" && b.type.name != "null")) {
            throw std::invalid_argument("Invalid pointer comparison");
        }
        return boolean((a.target.lock() == b.target.lock()) == (op == "=="));
    }
    if (a.type.name == "bool" && b.type.name == "bool" && comparison) {
        return boolean(compare(op, a.truth(), b.truth()));
    }
    if (a.type.name == "float" || b.type.name == "float") {
        auto x{a.raw.asFloat()}, y{b.raw.asFloat()};
        if (comparison) {
            return boolean(compare(op, x, y));
        }
        if ((op == "/" || op == "%") && y == 0) {
            throw std::domain_error("Division by zero");
        }
        double result{};
        if (op == "+") {
            result = x + y;
        } else if (op == "-") {
            result = x - y;
        } else if (op == "*") {
            result = x * y;
        } else if (op == "/") {
            result = x / y;
        } else if (op == "%") {
            result = std::fmod(x, y);
        } else {
            throw std::invalid_argument("Invalid floating point operation " + op);
        }
        if (!std::isfinite(result)) {
            throw std::overflow_error("Floating point overflow");
        }
        return {a.type.name == "float" ? a.type : b.type, Raw::floating(result)};
    }
    auto x{a.raw.asInt64()}, y{b.raw.asInt64()};
    if (comparison) {
        return boolean(compare(op, x, y));
    }
    auto target{a.type.name == "int" ? a.type : b.type.name == "int" ? b.type : type("int")};
    if (op == ">>" || op == "<<") {
        auto width{option<std::size_t>(*history.resolve(target.introducedIn, target.definition).definition, "bits")};
        if (y < 0 || static_cast<std::size_t>(y) >= width) {
            throw std::out_of_range("Invalid shift count");
        }
    }
    return number(checked(op, x, y), target);
}

} // namespace qilarium::language::detail
