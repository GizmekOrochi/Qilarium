/**
 * @file Types.cpp
 * @brief Primitive layouts, nominal compound types and literal readers.
 */
#include <internal/qilarium/language/features/Contributions.hpp>

namespace qilarium::language::features {

using namespace detail;

namespace {

Feature primitive(std::string name, std::size_t bits) {
    return contribution(
        std::move(name),
        {},
        [](BuildContext &c, const Descriptor &d) {
            auto width{option<std::size_t>(d, "bits")};
            if (!width || width > 1048576 || option<std::size_t>(d, "size") != (width + 7) / 8) {
                throw std::invalid_argument("Invalid primitive layout for " + d.name());
            }
            auto builder{c.types().definePrimitive(d.name())};
            builder.bits(width).alignmentBits(option<std::size_t>(d, "alignmentBits"));
            if (d.name() == "int" || d.name() == "char") {
                builder.signedType().representation<assets::types::IntegerRepresentation>();
            }
            if (d.name() == "float") {
                builder.representation<assets::types::FloatingPointRepresentation>(
                    width == 32 ? 8 : 11, width == 32 ? 24 : 53);
            }
            builder.commit();
        },
        {{"bits", bits}, {"size", (bits + 7) / 8}, {"alignmentBits", bits}});
}

void literal(Engine &e, std::string key, std::string type) {
    e.setStartDomain(domain);
    e.prefix<Expr>(domain, std::move(key), [type](Cursor &p) {
        auto &t{p.advance()};
        if (!t.suffix.empty()) {
            throw std::invalid_argument("Unexpected literal suffix " + t.suffix);
        }
        return node(Form::Literal, type, {}, t.text);
    });
}

} // namespace

Feature integerFeature() {
    return primitive("int", 32);
}

Feature floatFeature() {
    return primitive("float", 64);
}

Feature booleanFeature() {
    return primitive("bool", 8);
}

Feature characterFeature() {
    return primitive("char", 8);
}

Feature stringFeature() {
    return primitive("string", sizeof(void *) * 8);
}

Feature voidFeature() {
    return contribution("void");
}

Feature nativeHandleFeature() {
    return primitive("handle", sizeof(void *) * 8);
}

Feature pointerFeature() {
    return primitive("pointer", sizeof(void *) * 8);
}

Feature arrayFeature() {
    return contribution("array", {"scope"});
}

Feature functionTypeFeature() {
    return contribution("functionType", {"scope"});
}

Feature enumFeature() {
    return keyword("enum", "enum", {"scope", "int"});
}

Feature structFeature() {
    return keyword("struct", "struct");
}

Feature typeAliasFeature() {
    return keyword("typedef", "typedef");
}

Feature integerLiteralFeature() {
    return contribution("literal.int", {"int"}, [](BuildContext &c, const Descriptor &) {
        c.atomic().integer();
        c.types().bindLiteral(c.atomic().literals().back(), assets::types::TypeId{"int"});
        literal(c.engine(), "$int", "int");
    });
}

Feature floatLiteralFeature() {
    return contribution("literal.float", {"float"}, [](BuildContext &c, const Descriptor &) {
        c.atomic().floating();
        c.types().bindLiteral(c.atomic().literals().back(), assets::types::TypeId{"float"});
        literal(c.engine(), "$float", "float");
    });
}

Feature stringLiteralFeature() {
    return contribution("literal.string", {"string"}, [](BuildContext &c, const Descriptor &) {
        c.atomic().stringLiteral();
        c.types().bindLiteral(c.atomic().literals().back(), assets::types::TypeId{"string"});
        literal(c.engine(), "$string", "string");
    });
}

Feature booleanLiteralFeature() {
    return contribution("literal.bool", {"bool"}, [](BuildContext &c, const Descriptor &) {
        c.atomic().boolean();
        c.types().bindLiteral(c.atomic().literals().back(), assets::types::TypeId{"bool"});
        literal(c.engine(), "true", "bool");
        literal(c.engine(), "false", "bool");
    });
}

Feature nullLiteralFeature() {
    return contribution("literal.null", {"pointer"}, [](BuildContext &c, const Descriptor &) {
        for (auto token : {"null", "nullptr"}) {
            c.engine().ensureKeyword(token);
            literal(c.engine(), token, "null");
        }
    });
}

Feature characterLiteralFeature() {
    return contribution("literal.char", {"char"}, [](BuildContext &c, const Descriptor &) {
        c.engine().lexer().tokenRule(
            "nc.character", 100, [](std::string_view s) -> std::optional<lexer::TokenRuleMatch> {
                if (!s.starts_with('\'')) {
                    return {};
                }
                std::size_t n{1};
                if (s.size() < 3 || s[n] == '\'') {
                    throw std::invalid_argument("Invalid character");
                }
                char ch{s[n++]};
                if (ch == '\\') {
                    constexpr std::string_view keys{"nrt0'\"\\"};
                    auto index{keys.find(s[n++])};
                    if (index == std::string_view::npos) {
                        throw std::invalid_argument("Unknown character escape");
                    }
                    ch = "\n\r\t\0'\"\\"[index];
                }
                if (n >= s.size() || s[n] != '\'') {
                    throw std::invalid_argument("Expected one character");
                }
                lexer::TokenRuleMatch match{};
                match.length = n + 1;
                match.kind = token::Kind::String;
                match.text.assign(1, ch);
                match.tag = "nc.char";
                return match;
            });
        literal(c.engine(), "nc.char", "char");
    });
}

} // namespace qilarium::language::features
