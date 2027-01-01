/**
 * @file ScalarRules.cpp
 * @brief Type policies shared by TypeController clients and the interpreter.
 */
#include <internal/qilarium/language/features/ScalarRules.hpp>

namespace qilarium::language::detail {
using namespace assets::types;

ScalarInfo scalarInfo(const assets::types::PrimitiveType &primitive) {
    if (auto integer{dynamic_cast<const IntegerRepresentation *>(primitive.representation.get())}) {
        auto semantic{primitive.extensions.get<features::ScalarSemantics>()};
        auto format{primitive.signedness == PrimitiveSignedness::Unsigned ? ScalarFormat::Unsigned : ScalarFormat::Signed};
        ScalarInfo result{semantic ? semantic->format : format, primitive.bits};
        result.encoding = integer->encoding;
        return result;
    }
    if (auto info{primitive.extensions.get<features::ScalarSemantics>()}) {
        return {info->format, primitive.bits, info->fractionalBits};
    }
    if (auto fixed{dynamic_cast<const FixedPointRepresentation *>(primitive.representation.get())}) {
        return {ScalarFormat::Fixed, primitive.bits, fixed->fractionalBits};
    }
    if (dynamic_cast<const FloatingPointRepresentation *>(primitive.representation.get())) {
        return {ScalarFormat::Floating, primitive.bits};
    }
    return {ScalarFormat::Opaque, primitive.bits};
}

std::optional<ResultRole> scalarResult(std::string_view op, const ScalarInfo &left, const ScalarInfo &right) {
    const bool compare{op == "==" || op == "!=" || op == "<" || op == ">" || op == "<=" || op == ">="};
    if (op == "&&" || op == "||") {
        return ResultRole::Truth;
    }
    if (left.format == ScalarFormat::Text && right.format == ScalarFormat::Text) {
        if (compare || op == "+") {
            return compare ? ResultRole::Truth : ResultRole::Left;
        }
        return {};
    }
    if (!left.numeric() || !right.numeric()) {
        return {};
    }
    if (compare) {
        return ResultRole::Truth;
    }
    const bool arithmetic{op == "+" || op == "-" || op == "*" || op == "/" || op == "%"};
    if (left.real() || right.real()) {
        if (!arithmetic) {
            return {};
        }
        const bool first{left.real() &&
                         (!right.real() || (left.format == right.format && left.bits >= right.bits) ||
                          (left.format == ScalarFormat::Floating && right.format != ScalarFormat::Floating))};
        return first ? ResultRole::Left : ResultRole::Right;
    }
    if (!arithmetic && op != "&" && op != "|" && op != "^" && op != "<<" && op != ">>") {
        return {};
    }
    auto integer = [](ScalarInfo info) {
        return info.format == ScalarFormat::Signed || info.format == ScalarFormat::Unsigned;
    };
    return integer(left) ? ResultRole::Left : integer(right) ? ResultRole::Right : ResultRole::Integer;
}

namespace {

class ScalarRule final : public OperationSemanticRule {
    const BuildContext &context;
    std::string op;

public:
    ScalarRule(const BuildContext &c, std::string_view token) : context{c}, op{token} {}

    int priority() const noexcept override { return -100; }

    std::optional<SemanticOperationResolution>
    resolve(const TypeController &types, std::span<const TypeId> ids) const override {
        auto info = [&](const TypeId &id) {
            auto primitive{types.findPrimitive(id)};
            return primitive ? scalarInfo(*primitive) : ScalarInfo{};
        };
        auto left{info(ids.front())};
        if (ids.size() == 1) {
            if (op == "!") {
                return SemanticOperationResolution{TypeId{context.role(TypeRole::Truth)}};
            }
            if (op == "~" ? left.integral() : left.numeric()) {
                return SemanticOperationResolution{ids.front()};
            }
            return {};
        }
        auto role{scalarResult(op, left, info(ids.back()))};
        if (!role) {
            return {};
        }
        switch (*role) {
        case ResultRole::Truth: return SemanticOperationResolution{TypeId{context.role(TypeRole::Truth)}};
        case ResultRole::Integer: return SemanticOperationResolution{TypeId{context.role(TypeRole::Integer)}};
        case ResultRole::Left: return SemanticOperationResolution{ids.front()};
        case ResultRole::Right: return SemanticOperationResolution{ids.back()};
        }
        return {};
    }
};

} // namespace

void scalarOperations(BuildContext &c, std::initializer_list<std::string_view> tokens, bool unary) {
    for (auto op : tokens) {
        c.types().registerSemanticRule(c.operation(op, unary), std::make_unique<ScalarRule>(c, op));
    }
}

void scalarConversions(BuildContext &c) {
    c.types().setConversionFallback([](const TypeController &registry, const TypeId &from,
                                       const TypeId &to) -> std::optional<TypeConversion> {
        auto source{registry.findPrimitive(from)}, target{registry.findPrimitive(to)};
        if (target && scalarInfo(*target).format == ScalarFormat::Text) {
            return TypeConversion{to, ConversionKind::Explicit};
        }
        if (source && target && scalarInfo(*source).numeric() && scalarInfo(*target).numeric()) {
            return TypeConversion{to, ConversionKind::Implicit};
        }
        return {};
    });
}

} // namespace qilarium::language::detail

namespace qilarium::language {

void BuildContext::selectRole(TypeRole role, std::string name) {
    using namespace detail;
    auto &type{types().requirePrimitive(name)};
    const auto format{scalarInfo(type).format};
    const bool compatible{
        (role == TypeRole::Integer && format == ScalarFormat::Signed) ||
        (role == TypeRole::Real && (format == ScalarFormat::Floating || format == ScalarFormat::Fixed)) ||
        (role == TypeRole::Truth && format == ScalarFormat::Boolean) ||
        (role == TypeRole::Character && format == ScalarFormat::Character) ||
        (role == TypeRole::Text && format == ScalarFormat::Text)};
    if (!compatible) {
        throw std::invalid_argument("Incompatible scalar role for " + name);
    }
    roles_.insert_or_assign(role, type.id.name);
}

Feature features::scalarRoleFeature(std::string role, std::string type) {
    using namespace detail;
    static const std::map<std::string, TypeRole> roles{
        {"integer", TypeRole::Integer}, {"real", TypeRole::Real}, {"truth", TypeRole::Truth},
        {"character", TypeRole::Character}, {"text", TypeRole::Text}};
    auto it{roles.find(role)};
    if (it == roles.end()) {
        throw std::invalid_argument("Unknown scalar role " + role);
    }
    auto feature{contribution("type.role." + role, {type}, {}, {{"target", type}})};
    feature.bind = [id = it->second](BuildContext &c, const Descriptor &d, const QualifyType &) {
        c.selectRole(id, option<std::string>(d, "target"));
    };
    return feature;
}

} // namespace qilarium::language
