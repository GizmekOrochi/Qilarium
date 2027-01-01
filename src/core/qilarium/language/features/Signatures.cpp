/**
 * @file Signatures.cpp
 * @brief Bind ordered signatures and conversion edges in the prepared type registry.
 */
#include <internal/qilarium/language/features/Contributions.hpp>

#include <algorithm>

namespace qilarium::language::detail {
namespace {

class FallbackRule final : public assets::types::OperationSemanticRule {
    std::string handler;

public:
    explicit FallbackRule(std::string name) : handler{std::move(name)} {}

    std::optional<assets::types::SemanticOperationResolution>
    resolve(const assets::types::TypeController &, std::span<const assets::types::TypeId> operands) const override {
        assets::types::SemanticOperationResolution match{operands.front()};
        match.extensions.set(features::Handler{handler, true});
        return match;
    }
};

} // namespace

Feature operatorFallback(std::string token, Feature feature) {
    feature.bind = [token](BuildContext &c, const Descriptor &d, const QualifyType &) {
        c.types().registerSemanticRule(c.operation(token),
                                       std::make_unique<FallbackRule>(option<std::string>(d, "handler")));
    };
    return feature;
}
} // namespace qilarium::language::detail

namespace qilarium::language::features {
namespace {
using namespace assets::types;
using namespace detail;

// An active identity uses its normal SDK key. Historical identities have distinct
// nominal keys. Their storage still belongs to the revision which introduced them.
TypeId bindType(BuildContext &c, const QualifyType &qualify, const std::string &name) {
    auto split{name.find("::")};
    if (split == std::string::npos) {
        return c.types().requireType(TypeId{name}).id;
    }
    const auto bare{name.substr(split + 2)};
    if (c.types().hasType(bare) && qualify(bare) == name) {
        return TypeId{bare};
    }
    TypeId key{name};
    if (!c.types().hasType(name)) {
        c.types().registerType(std::make_unique<TypeDefinition>(key));
    }
    return key;
}

void depend(Dependencies &deps, const std::string &name) {
    if (!name.empty() && name.find("::") == std::string::npos &&
        std::find(deps.begin(), deps.end(), name) == deps.end()) {
        deps.push_back(name);
    }
}

std::string operatorKey(const std::string &token, const std::vector<std::string> &types, bool generic) {
    std::string key{generic ? "operator.generic." : "operator."};
    key += token;
    for (const auto &name : types) {
        key += "." + name;
    }
    return key;
}

} // namespace

Feature operatorFeature(std::string token, std::vector<std::string> operands, std::string result, std::string handler) {
    if (token.empty() || (operands.size() != 1 && operands.size() != 2) || handler.empty()) {
        throw std::invalid_argument("Invalid operator signature");
    }
    Dependencies deps{"call"};
    const bool generic{operands.front().find("::") == std::string::npos};
    for (const auto &name : operands) {
        if (name.empty() || (name.find("::") == std::string::npos) != generic) {
            throw std::invalid_argument("Inconsistent operator operand identities");
        }
        depend(deps, name);
    }
    depend(deps, result);
    Options options{{"handler", std::move(handler)}};
    if (!result.empty()) {
        options.emplace_back("result", result);
    }
    auto feature{contribution(operatorKey(token, operands, generic), std::move(deps), {}, std::move(options))};
    feature.bind = [token, operands, generic, infer = result.empty()](BuildContext &c, const Descriptor &d,
                                                                     const QualifyType &qualify) {
        if (generic) {
            auto current{operands};
            for (auto &name : current) {
                name = qualify(name);
            }
            if (c.engine().hasFeature(operatorKey(token, current, false))) {
                return; // A pinned signature overrides only its own specialization.
            }
        }
        OperationSignature signature{};
        for (auto &name : operands) {
            signature.operands.push_back(bindType(c, qualify, name));
        }
        signature.result = infer ? signature.operands.front() : bindType(c, qualify, option<std::string>(d, "result"));
        signature.extensions.set(Handler{option<std::string>(d, "handler"), infer});
        c.types().registerOperation(c.operation(token, operands.size() == 1), std::move(signature));
    };
    return feature;
}

Feature conversionFeature(std::string source, std::string target, std::string handler, ConversionKind kind,
                          std::size_t rank) {
    Dependencies deps{"conversion"};
    depend(deps, source);
    depend(deps, target);
    if (source.empty() || target.empty() || source == target || !rank) {
        throw std::invalid_argument("Invalid direct conversion");
    }
    auto feature{contribution("cast." + source + "." + target, std::move(deps), {},
                              {{"handler", std::move(handler)}, {"implicit", kind == ConversionKind::Implicit},
                               {"bitcast", kind == ConversionKind::Bitcast}, {"rank", rank}})};
    feature.bind = [source, target](BuildContext &c, const Descriptor &d, const QualifyType &qualify) {
        if (source.find("::") == std::string::npos && target.find("::") == std::string::npos &&
            c.engine().hasFeature("cast." + qualify(source) + "." + qualify(target))) {
            return;
        }
        auto from{bindType(c, qualify, source)};
        auto to{bindType(c, qualify, target)};
        if (from == to) {
            throw std::invalid_argument("Redundant conversion");
        }
        ExtensionSet metadata{};
        metadata.set(Handler{option<std::string>(d, "handler")});
        auto mode{option<bool>(d, "implicit") ? ConversionKind::Implicit : ConversionKind::Explicit};
        if (option<bool>(d, "bitcast")) {
            if (mode == ConversionKind::Implicit || !option<std::string>(d, "handler").empty()) {
                throw std::invalid_argument("A bitcast must be explicit and have no handler");
            }
            if (c.layouts().hasLayout(from) && c.layouts().hasLayout(to) &&
                c.layouts().compute(from).bitSize != c.layouts().compute(to).bitSize) {
                throw std::invalid_argument("Bitcast requires equal bit widths");
            }
            mode = ConversionKind::Bitcast;
        }
        auto rank{option<std::size_t>(d, "rank")};
        if (!rank) {
            throw std::invalid_argument("Invalid conversion rank");
        }
        c.types().registerConversion(from, to, mode, rank, std::move(metadata));
    };
    return feature;
}

} // namespace qilarium::language::features
