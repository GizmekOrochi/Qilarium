/**
 * @file BooleanLiteralAtomic.cpp
 * @brief Implementation of BooleanLiteralAtomic in the literals module.
 *
 * @see qilarium/assets/atomic/literals/BooleanLiteralAtomic.hpp
 */

#include "qilarium/assets/atomic/literals/BooleanLiteralAtomic.hpp"
#include "qilarium/assets/atomic/AtomicIds.hpp"
#include "qilarium/assets/AssetTraits.hpp"

#include "qilarium/assets/atomic/AtomicController.hpp"

#include <stdexcept>
#include <utility>
#include <variant>

namespace qilarium::assets::atomic::literals {

/**
 * @brief Constructs a `BooleanLiteralAtomic` instance.
 *
 * @param nodeKind Value supplied for `nodeKind`.
 * @param tokens Value supplied for `tokens`.
 */
BooleanLiteralAtomic::BooleanLiteralAtomic(std::string nodeKind, BooleanLiteralTokens tokens)
    : nodeKind_{std::move(nodeKind)}, tokens_{std::move(tokens)} {
    if (nodeKind_.empty()) {
        throw std::runtime_error("BooleanLiteralAtomic::BooleanLiteralAtomic: node kind cannot be empty");
    }

    if (tokens_.trueToken.empty() || tokens_.falseToken.empty()) {
        throw std::runtime_error("BooleanLiteralAtomic::BooleanLiteralAtomic: boolean tokens cannot be empty");
    }

    if (tokens_.trueToken == tokens_.falseToken) {
        throw std::runtime_error("BooleanLiteralAtomic::BooleanLiteralAtomic: true and false tokens must be distinct");
    }
}

/**
 * @brief Implements the `info` operation.
 *
 * @return Value produced by the operation.
 */
LiteralInfo BooleanLiteralAtomic::info() const {
    return {
        "core.literal.boolean",
        "0.1.0",
        "Boolean literal atomic",
        nodeKind_,
        TokenPattern::keywordText(tokens_.trueToken),
        {"literal.boolean", "expression.atom"},
        {}};
}

/**
 * @brief Installs the behavior provided by `install`.
 *
 * @param controller Value supplied for `controller`.
 */
void BooleanLiteralAtomic::install(AtomicController &controller) const {
    controller.registerPattern(TokenPattern::keywordText(tokens_.trueToken));
    controller.registerPattern(TokenPattern::keywordText(tokens_.falseToken));

    controller.engine().node(
        {.kind = nodeKind_,
         .fields = {{.name = fields::Value.value, .kind = ast::FieldKind::Bool, .required = true}},
         .traits = {qilarium::assets::traits::Expression, qilarium::assets::traits::Literal},
         .doc = "Boolean literal expression"});

    const std::string domain{controller.expressionDomain()};
    const std::string kind{nodeKind_};
    const std::string trueToken{tokens_.trueToken};

    const auto makeBoolean{[kind, trueToken](parser::ParserContext &context) {
        const token::Token item{context.consumeKind(token::Kind::Keyword)};
        ast::NodePtr node{ast::Node::make(kind)};
        node->set(fields::Value, item.text == trueToken);
        return node;
    }};

    controller.engine().prefix(domain, tokens_.trueToken, makeBoolean);
    controller.engine().prefix(domain, tokens_.falseToken, makeBoolean);

    controller.engine().expression(kind, [](const ast::Node &node, runtime::RuntimeContext &) {
        const ast::Field &field{node.field(fields::Value)};
        return runtime::Value::boolean(std::get<bool>(field));
    });
}

void BooleanLiteralAtomic::reflect(Properties &properties) const {
    LiteralFeature::reflect(properties);
    properties.bind<BooleanLiteralAtomic>(
        "tokens", [](const auto &f) { return f.tokens_; }, [](auto &f, const auto &value) { f.setTokens(value); });
}

void BooleanLiteralAtomic::setTokens(BooleanLiteralTokens tokens) {
    if (tokens.trueToken.empty() || tokens.falseToken.empty() || tokens.trueToken == tokens.falseToken) {
        throw std::invalid_argument("Boolean keywords must be nonempty and distinct");
    }
    tokens_ = std::move(tokens);
}

void BooleanLiteralAtomic::setPattern(const TokenPattern &pattern) {
    if (pattern.mode != TokenPatternMode::Text || !pattern.keyword || !pattern.tokenKey.empty() ||
        !pattern.suffix.empty() || !pattern.suffixPattern.empty()) {
        throw std::invalid_argument("Boolean literals require a keyword");
    }
    setTokens({pattern.token, tokens_.falseToken});
}

} // namespace qilarium::assets::atomic::literals
