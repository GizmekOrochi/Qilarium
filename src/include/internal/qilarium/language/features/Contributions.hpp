/**
 * @file Contributions.hpp
 * @brief Shared descriptor factories and the engine's typed expression domain.
 */
#pragma once

#include <qilarium/language/Features.hpp>
#include <qilarium/language/definition/BuildContext.hpp>

namespace qilarium::language::detail {

using Descriptor = controllers::EngineFeature;
using Dependencies = std::vector<std::string>;
using Installer = decltype(Feature::install);
using Options = std::vector<std::pair<std::string, std::any>>;
using Engine = controllers::EngineController;
using Cursor = parser::ParserContext;
using Token = token::Token;

/**
 * @class Config
 * @brief The engine copies these properties with the descriptor, including on historical forks.
 */
class Config final : public Descriptor {
public:
    Config(std::string id, Options options) : Descriptor{std::move(id)} {
        provides("language." + name());
        for (auto &[key, value] : options) {
            property(std::move(key), std::move(value));
        }
    }
};

inline Feature contribution(std::string id, Dependencies deps = {}, Installer install = {}, Options props = {}) {
    return {std::make_shared<const Config>(std::move(id), std::move(props)), std::move(deps), std::move(install)};
}

template <class T>
T option(const Descriptor &descriptor, std::string_view name) {
    return std::any_cast<T>(descriptor.get(name));
}

Feature operatorFallback(std::string token, Feature feature);
Feature keyword(std::string id, std::string spelling, Dependencies deps = {"scope"}, std::string action = {});
void infix(Engine &engine, const std::string &op, int priority, bool right = false);

/**
 * @enum Form
 * @brief Primitives produce immutable syntax. Side effects happen only when the evaluator visits a node.
 */
enum class Form { Name, Literal, Prefix, Postfix, Binary, Select, Member, Call, Index, List, Cast };
struct Expression;
using Expr = std::shared_ptr<const Expression>;
using Arguments = std::vector<Expr>;

struct Expression {
    Form form{};
    std::string name{};
    Arguments children{};
    std::string value{};
    unsigned depth{};
};

Expr node(Form form, std::string name, Arguments children = {}, std::string value = {});
inline constexpr auto domain{"language.expr"};

inline Expr expression(Cursor &cursor, int priority = 0) {
    return cursor.parseAs<Expr>(domain, priority);
}

Arguments arguments(Cursor &cursor, const std::string &end);

} // namespace qilarium::language::detail
