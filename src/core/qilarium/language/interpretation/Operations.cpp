/**
 * @file Operations.cpp
 * @brief Ordered overloads precede direct conversions. No transitive cast search.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

#include <algorithm>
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

std::optional<Datum> Execution::overload(const std::string &op, Values &args, VersionId revision,
                                         std::optional<Type> &resultType) {
    using namespace assets::types;
    auto snapshot{revision == version ? nullptr : history.prepare(revision)};
    auto &context{snapshot ? snapshot->rules() : rules};
    std::vector<TypeId> ids{};
    for (const auto &arg : args) {
        ids.push_back(semanticId(arg.type, revision));
    }
    auto selected{context.types().resolveOperationDetailed(context.operation(op, args.size() == 1), ids)};
    if (!selected.ok()) {
        // Wrappers and unregistered historical operands have no concrete SDK key.
        if (selected.status == OperationResolutionStatus::UnknownOperand && args.size() == 2 &&
            context.engine().hasFeature("operator." + op)) {
            auto handler{option<std::string>(*context.engine().feature("operator." + op), "handler")};
            return callName(handler, args, revision);
        }
        if (selected.status != OperationResolutionStatus::NoMatch &&
            selected.status != OperationResolutionStatus::UnknownOperand) {
            throw std::invalid_argument(selected.diagnostic.message);
        }
        return {};
    }
    const auto &match{*selected.resolution};
    for (const auto &step : match.conversions) {
        auto &arg{args.at(step.operandIndex)};
        arg = convert(std::move(arg), type(step.target.name, revision), false, revision);
    }
    resultType = type(match.result.name, revision);
    if (auto handler{match.extensions.get<features::Handler>()}) {
        auto result{callName(handler->name, args, revision, handler->inferResult ? nullptr : &*resultType)};
        if (!handler->inferResult && result.type != *resultType) {
            throw std::invalid_argument("Operator " + op + " returned an incompatible type: " + qualified(result.type));
        }
        return result;
    }
    return {};
}

Datum Execution::binary(const std::string &op, Datum lhs, Datum rhs, std::optional<VersionId> origin) {
    const auto revision{origin.value_or(version)};
    auto prepared{revision == version ? nullptr : history.prepare(revision)};
    const auto &context{prepared ? prepared->rules() : rules};
    Values args{};
    args.reserve(2);
    args.push_back(std::move(lhs));
    args.push_back(std::move(rhs));
    std::optional<Type> resolved{};
    if (auto result{overload(op, args, revision, resolved)}) {
        return std::move(*result);
    }
    auto &a{args[0]}, &b{args[1]};
    if (a.type != b.type && a.type.name == b.type.name) {
        auto x{semanticId(a.type, revision)}, y{semanticId(b.type, revision)};
        auto ab{context.types().findConversion(x, y)}, ba{context.types().findConversion(y, x)};
        if (ab && ab->isImplicit() && (!ba || !ba->isImplicit() || ab->rank < ba->rank)) {
            a = convert(a, b.type, false, revision);
        } else if (ba && ba->isImplicit() && (!ab || !ab->isImplicit() || ba->rank < ab->rank)) {
            b = convert(b, a.type, false, revision);
        } else if (ab && ba && ab->isImplicit() && ba->isImplicit()) {
            throw std::invalid_argument("Ambiguous conversion for operator " + op);
        } else {
            throw std::invalid_argument("No operator for " + qualified(a.type) + " " + op + " " + qualified(b.type));
        }
    }
    if (op == "&&" || op == "||") {
        return boolean(b.truth());
    }
    bool comparison{op == "==" || op == "!=" || op == "<" || op == ">" || op == "<=" || op == ">="};
    const auto left{scalar(a.type)}, right{scalar(b.type)};
    if (!resolved) {
        // Old values outside the active registry retain the same promotion policy.
        if (auto role{scalarResult(op, left, right)}) {
            switch (*role) {
            case ResultRole::Left: resolved = a.type; break;
            case ResultRole::Right: resolved = b.type; break;
            case ResultRole::Integer: resolved = type(context.role(TypeRole::Integer), revision); break;
            case ResultRole::Truth: resolved = type(context.role(TypeRole::Truth), revision); break;
            }
        }
    }
    if (left.format == ScalarFormat::Text && right.format == ScalarFormat::Text) {
        if (op == "+") {
            return scalarValue(a.type, Raw::string(str(a) + str(b)));
        }
        return boolean(compare(op, str(a), str(b)));
    }
    if (a.type.kind == TypeKind::Pointer || b.type.kind == TypeKind::Pointer || a.type.kind == TypeKind::Null || b.type.kind == TypeKind::Null) {
        if ((op != "==" && op != "!=") || (a.type != b.type && a.type.kind != TypeKind::Null && b.type.kind != TypeKind::Null)) {
            throw std::invalid_argument("Invalid pointer comparison");
        }
        return boolean((a.target.lock() == b.target.lock()) == (op == "=="));
    }
    if (left.format == ScalarFormat::Boolean && right.format == ScalarFormat::Boolean && comparison) {
        return boolean(compare(op, a.truth(), b.truth()));
    }
    if (!left.numeric() || !right.numeric()) {
        throw std::invalid_argument("No operator for " + qualified(a.type) + " " + op + " " + qualified(b.type));
    }
    const auto real = [](const Datum &d, ScalarInfo info) {
        return info.format == ScalarFormat::Boolean ? static_cast<double>(d.truth()) : d.transport().asFloat();
    };
    if (left.real() || right.real()) {
        auto x{real(a, left)}, y{real(b, right)};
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
        return scalarValue(resolved.value(), Raw::floating(result));
    }
    auto x{left.format == ScalarFormat::Boolean ? static_cast<std::int64_t>(a.truth()) : a.transport().asInt64()};
    auto y{right.format == ScalarFormat::Boolean ? static_cast<std::int64_t>(b.truth()) : b.transport().asInt64()};
    if (comparison) {
        return boolean(compare(op, x, y));
    }
    if (!resolved) {
        throw std::invalid_argument("No operator for " + qualified(a.type) + " " + op + " " + qualified(b.type));
    }
    const auto &target{*resolved};
    if (op == ">>" || op == "<<") {
        auto width{scalar(target).bits};
        if (y < 0 || static_cast<std::size_t>(y) >= width) {
            throw std::out_of_range("Invalid shift count");
        }
    }
    return number(checked(op, x, y), target);
}

} // namespace qilarium::language::detail
