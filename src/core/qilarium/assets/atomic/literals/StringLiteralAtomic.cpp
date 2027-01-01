/**
 * @file StringLiteralAtomic.cpp
 * @brief Implementation of StringLiteralAtomic in the literals module.
 *
 * @see qilarium/assets/atomic/literals/StringLiteralAtomic.hpp
 */

#include "qilarium/assets/atomic/literals/StringLiteralAtomic.hpp"
#include "qilarium/assets/atomic/AtomicIds.hpp"
#include "qilarium/assets/AssetTraits.hpp"

#include "qilarium/assets/atomic/AtomicController.hpp"
#include "qilarium/assets/atomic/literals/LiteralParsing.hpp"

#include <stdexcept>
#include <utility>

namespace qilarium::assets::atomic::literals {

/**
 * @brief Constructs a `StringLiteralAtomic` instance.
 *
 * @param nodeKind Value supplied for `nodeKind`.
 * @param pattern Value supplied for `pattern`.
 */
StringLiteralAtomic::StringLiteralAtomic(std::string nodeKind, TokenPattern pattern)
    : PatternLiteralFeature{std::move(pattern)}, nodeKind_{std::move(nodeKind)} {
    if (nodeKind_.empty()) {
        throw std::runtime_error("StringLiteralAtomic::StringLiteralAtomic: node kind cannot be empty");
    }
}

/**
 * @brief Implements the `info` operation.
 *
 * @return Value produced by the operation.
 */
LiteralInfo StringLiteralAtomic::info() const {
    return {
        "core.literal.string",
        "0.1.0",
        "String literal atomic",
        nodeKind_,
        pattern_,
        {"literal.string", "expression.atom"},
        {}};
}

/**
 * @brief Installs the behavior provided by `install`.
 *
 * @param controller Value supplied for `controller`.
 */
void StringLiteralAtomic::install(AtomicController &controller) const {
    controller.registerPattern(pattern_);

    controller.engine().node(
        {.kind = nodeKind_,
         .fields = {{.name = fields::Value.value, .kind = ast::FieldKind::String, .required = true}},
         .traits = {qilarium::assets::traits::Expression, qilarium::assets::traits::Literal},
         .doc = "String literal expression"});

    const std::string domain{controller.expressionDomain()};
    const std::string kind{nodeKind_};
    const auto preparedPattern{detail::prepareSuffixPattern(pattern_, "StringLiteralAtomic::install")};
    const TokenPattern &pattern{preparedPattern.pattern};
    const std::string key{pattern.tokenKey.empty() ? pattern.token : pattern.tokenKey};

    controller.engine().prefix(domain, key, [kind, preparedPattern](parser::ParserContext &context) {
        const token::Token item{context.consumeKind(token::Kind::String)};
        detail::validateSuffix(preparedPattern, item, "StringLiteralAtomic::install");
        ast::NodePtr node{ast::Node::make(kind)};
        if (!item.suffix.empty()) {
            node->metadata().set("suffix", item.suffix);
        }
        node->set(fields::Value, item.text);

        return node;
    });

    controller.engine().expression(kind, [](const ast::Node &node, runtime::RuntimeContext &) {
        return runtime::Value::string(node.str(fields::Value));
    });
}

} // namespace qilarium::assets::atomic::literals
