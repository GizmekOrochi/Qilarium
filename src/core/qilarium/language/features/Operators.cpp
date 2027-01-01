/**
 * @file Operators.cpp
 * @brief Pratt binding powers, associativity and lazy expression forms.
 */
#include <internal/qilarium/language/features/ScalarRules.hpp>

namespace qilarium::language::detail {

void infix(Engine &engine, const std::string &op, int priority, bool right) {
    if (priority < 1 || priority > 98) {
        throw std::invalid_argument("Precedence must be within 1..98");
    }
    engine.ensureSymbol(op);
    engine.infix<Expr>(
        domain,
        op,
        priority,
        right ? parser::Associativity::Right : parser::Associativity::Left,
        [](Cursor &, Expr a, const Token &t, Expr b) {
            return node(Form::Binary, t.text, {std::move(a), std::move(b)});
        });
}

} // namespace qilarium::language::detail

namespace qilarium::language::features {

using namespace detail;

namespace {

void prefix(Engine &e, const std::string &op) {
    e.ensureSymbol(op);
    e.prefix<Expr>(domain, op, [op](Cursor &p) {
        p.advance();
        return node(Form::Prefix, op, {expression(p, 100)});
    });
}

void member(Engine &e, const std::string &token) {
    e.ensureSymbol(token);
    e.postfix<Expr>(domain, token, 110, [](Cursor &p, Expr target, const Token &op) {
        if (p.cur().kind != token::Kind::Identifier && p.cur().kind != token::Kind::Keyword) {
            throw std::invalid_argument("Expected member");
        }
        return node(Form::Member, p.advance().text, {std::move(target)}, op.text);
    });
}

} // namespace

Feature arithmeticFeature() {
    return contribution(
        "arithmetic",
        {"literal.int"},
        [](BuildContext &c, const Descriptor &d) {
            auto &e{c.engine()};
            auto power{option<int>(d, "precedence")};
            if (power < 1 || power > 93) {
                throw std::invalid_argument("Invalid arithmetic precedence");
            }
            c.atomic().standardNumericOperations();
            scalarOperations(c, {"+", "-", "*", "/", "%"});
            scalarOperations(c, {"+", "-"}, true);
            for (auto op : {"+", "-"}) {
                infix(e, op, power);
                prefix(e, op);
            }
            for (auto op : {"*", "/", "%"}) {
                infix(e, op, power + 5);
            }
        },
        {{"precedence", 70}});
}

Feature comparisonFeature() {
    return contribution("comparison", {"literal.int", "bool"}, [](BuildContext &c, const Descriptor &) {
        c.atomic().standardComparisonOperations();
        scalarOperations(c, {"<", ">", "<=", ">=", "==", "!="});
        for (auto op : {"==", "!="}) {
            infix(c.engine(), op, 45);
        }
        for (auto op : {"<", ">", "<=", ">="}) {
            infix(c.engine(), op, 50);
        }
    });
}

Feature logicalFeature() {
    return contribution("logical", {"literal.bool"}, [](BuildContext &c, const Descriptor &) {
        c.atomic().standardLogicalOperations();
        scalarOperations(c, {"||", "&&"});
        scalarOperations(c, {"!"}, true);
        infix(c.engine(), "||", 15);
        infix(c.engine(), "&&", 20);
        prefix(c.engine(), "!");
    });
}

Feature bitwiseFeature() {
    return contribution("bitwise", {"int"}, [](BuildContext &c, const Descriptor &) {
        auto &e{c.engine()};
        scalarOperations(c, {"|", "^", "&", "<<", ">>"});
        scalarOperations(c, {"~"}, true);
        prefix(e, "~");
        infix(e, "|", 25);
        infix(e, "^", 30);
        infix(e, "&", 35);
        infix(e, "<<", 60);
        infix(e, ">>", 60);
    });
}

Feature assignmentFeature() {
    return contribution(
        "assignment",
        {"variable"},
        [](BuildContext &c, const Descriptor &) {
            for (auto op : {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="}) {
                infix(c.engine(), op, 5, true);
            }
        },
        {{"enabled", true}});
}

Feature incrementFeature() {
    return contribution("increment", {"assignment", "arithmetic"}, [](BuildContext &c, const Descriptor &) {
        for (auto op : {"++", "--"}) {
            prefix(c.engine(), op);
            c.engine().postfix<Expr>(domain, op, 110, [](Cursor &, Expr arg, const Token &t) {
                return node(Form::Postfix, t.text, {std::move(arg)});
            });
        }
    });
}

Feature addressFeature() {
    return contribution("address", {"pointer"}, [](BuildContext &c, const Descriptor &) {
        prefix(c.engine(), "&");
        c.atomic().registerPattern(assets::atomic::TokenPattern::text("*"));
        prefix(c.engine(), "*");
    });
}

Feature memberAccessFeature() {
    return contribution("member", {"scope"}, [](BuildContext &c, const Descriptor &) {
        member(c.engine(), ".");
        member(c.engine(), "->");
    });
}

Feature indexFeature() {
    return contribution("index", {"array"}, [](BuildContext &c, const Descriptor &) {
        c.engine().postfix<Expr>(domain, "[", 110, [](Cursor &p, Expr a, const Token &) {
            auto subscript{expression(p)};
            p.consume("]");
            return node(Form::Index, "", {std::move(a), std::move(subscript)});
        });
    });
}

Feature conditionalFeature() {
    return contribution("conditional", {"scope"}, [](BuildContext &c, const Descriptor &) {
        c.engine().ensureSymbol("?");
        c.engine().postfix<Expr>(domain, "?", 10, [](Cursor &p, Expr test, const Token &) {
            auto yes{expression(p)};
            p.consume(":");
            return node(Form::Select, "", {std::move(test), std::move(yes), expression(p, 10)});
        });
    });
}

Feature castFeature() {
    return contribution("cast", {"scope"}, [](BuildContext &c, const Descriptor &) {
        scalarConversions(c);
        // Try the C prefix cast first. Parenthesized expressions fall back to scope.
        c.engine().prefixFallback<Expr>(domain, "(", [&c](Cursor &p) -> std::optional<Expr> {
            auto type{p.peek().text};
            if (p.peek(2).syntaxText() != ")" || !c.types().hasType(type)) {
                return {};
            }
            p.advance();
            p.advance();
            p.advance();
            return node(Form::Cast, type, {expression(p, 100)});
        });
    });
}

Feature historicalAccessFeature() {
    return contribution(
        "historical", {"member"}, [](BuildContext &c, const Descriptor &) { member(c.engine(), "::"); });
}

Feature reflectFeature() {
    return contribution("reflect", {"call", "handle"});
}

Feature getFeature() {
    return contribution("get", {"reflect"});
}

Feature setFeature() {
    return contribution("set", {"reflect"});
}

Feature propertyAccessFeature() {
    return contribution("property", {"member", "reflect"});
}

Feature languageAccessFeature() {
    return contribution("language", {"property"});
}

Feature featureAccessFeature() {
    return contribution("features", {"language", "get"});
}

Feature featureDefinitionFeature() {
    return contribution("define", {"features", "set"});
}

Feature interpretFeature() {
    return contribution("interpret", {"language", "string"});
}

Feature syntaxDefinitionFeature() {
    return contribution("syntax", {"define"});
}

Feature conversionDefinitionFeature() {
    return contribution("conversion", {"define", "cast"});
}

} // namespace qilarium::language::features
