/**
 * @file Control.cpp
 * @brief Configurable statement spellings and common scope syntax.
 */
#include <internal/qilarium/language/features/Contributions.hpp>

#include <cctype>

namespace qilarium::language::detail {

Feature keyword(std::string id, std::string spelling, Dependencies deps, std::string action) {
    if (action.empty()) {
        action = id;
    }
    return contribution(
        std::move(id),
        std::move(deps),
        [action](BuildContext &c, const Descriptor &d) {
            auto word{option<std::string>(d, "keyword")};
            if (word.empty() || std::isdigit(static_cast<unsigned char>(word.front())) ||
                word.find_first_not_of("_abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") !=
                    std::string::npos) {
                throw std::invalid_argument("Invalid keyword " + word);
            }
            c.keyword(word, action);
        },
        {{"keyword", std::move(spelling)}});
}

Expr node(Form form, std::string name, Arguments children, std::string value) {
    unsigned depth{1};
    for (auto &child : children) {
        depth = std::max(depth, child->depth + 1);
    }
    if (depth > 192) {
        throw std::invalid_argument("Expression nesting limit");
    }
    return std::make_shared<const Expression>(form, std::move(name), std::move(children), std::move(value), depth);
}

Arguments arguments(Cursor &cursor, const std::string &end) {
    Arguments result{};
    if (!cursor.check(end)) {
        for (;;) {
            result.push_back(expression(cursor));
            if (!cursor.check(",")) {
                break;
            }
            cursor.advance();
            if (end == "}" && cursor.check(end)) {
                break;
            }
        }
    }
    cursor.consume(end);
    return result;
}

} // namespace qilarium::language::detail

namespace qilarium::language::features {

using namespace detail;

Feature scopeFeature() {
    return contribution("scope", {}, [](BuildContext &c, const Descriptor &d) {
        c.intrinsic(TypeKind::List, "list", d.name());
        auto &e{c.engine()};
        for (auto token : {"(", ")", "[", "]", "{", "}", ",", ";", ":"}) {
            e.ensureSymbol(token);
        }
        e.prefix<Expr>(domain, "$identifier", [](Cursor &p) { return node(Form::Name, p.advance().text); });
        e.prefix<Expr>(domain, "(", [](Cursor &p) {
            p.advance();
            auto result{expression(p)};
            p.consume(")");
            return result;
        });
        e.prefix<Expr>(domain, "{", [](Cursor &p) {
            p.advance();
            return node(Form::List, "", arguments(p, "}"));
        });
        c.essentials().installProgram();
        e.setStartDomain(domain);
    });
}

Feature variableFeature() {
    return contribution("variable", {"scope"}, [](BuildContext &c, const Descriptor &d) {
        c.intrinsic(TypeKind::Inferred, "auto", d.name());
    });
}

Feature constantFeature() {
    return keyword("const", "const", {"variable"});
}

Feature ifFeature() {
    return keyword("if", "if");
}

Feature whileFeature() {
    return keyword("while", "while");
}

Feature forFeature() {
    return keyword("for", "for");
}

Feature doWhileFeature() {
    return keyword("do", "do", {"while"});
}

Feature switchFeature() {
    return keyword("switch", "switch");
}

Feature breakFeature() {
    return keyword("break", "break");
}

Feature continueFeature() {
    return keyword("continue", "continue");
}

Feature returnFeature() {
    return keyword("return", "return");
}

Feature importFeature() {
    return keyword("import", "import", {"scope", "literal.string"});
}

Feature exportFeature() {
    return keyword("export", "export");
}

Feature functionFeature() {
    return contribution("function", {"functionType", "variable"});
}

Feature callFeature() {
    return contribution("call", {"scope"}, [](BuildContext &c, const Descriptor &) {
        c.engine().postfix<Expr>(domain, "(", 110, [](Cursor &p, Expr target, const Token &) {
            auto args{arguments(p, ")")};
            args.insert(args.begin(), std::move(target));
            return node(Form::Call, "", std::move(args));
        });
        c.engine().expression("LanguageArgument", [](const ast::Node &n, runtime::RuntimeContext &) {
            auto *value{n.metadata().get<runtime::Value>("value")};
            if (!value) {
                throw std::invalid_argument("Missing native argument");
            }
            return *value;
        });
    });
}

} // namespace qilarium::language::features
