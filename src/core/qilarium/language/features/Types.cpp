/**
 * @file Types.cpp
 * @brief Primitive layouts, nominal compound types and literal readers.
 */
#include <internal/qilarium/language/features/ScalarRules.hpp>

#include <algorithm>
#include <cctype>

namespace qilarium::language::features {

using namespace detail;

Feature primitiveFeature(std::string name, std::size_t bits, std::size_t alignmentBits, std::string format,
                         std::size_t fractionalBits, std::string byteOrder) {
    return contribution(
        std::move(name),
        {},
        [](BuildContext &c, const Descriptor &d) {
            using namespace assets::types;
            auto width{option<std::size_t>(d, "bits")};
            auto alignment{option<std::size_t>(d, "alignmentBits")};
            auto format{option<std::string>(d, "representation")};
            if (!width || width > 1048576 || !alignment ||
                option<std::size_t>(d, "size") != (width + 7) / 8) {
                throw std::invalid_argument("Invalid primitive layout for " + d.name());
            }
            auto builder{c.types().definePrimitive(d.name())};
            builder.bits(width).alignmentBits(alignment);
            auto order{option<std::string>(d, "byteOrder")};
            if (order != "native" && order != "little" && order != "big") {
                throw std::invalid_argument("Unsupported byte order " + order);
            }
            if (order != "native" && (width % 8 || format == "bool" || format == "text" || format == "opaque")) {
                throw std::invalid_argument("Explicit byte order requires a whole-byte numeric representation");
            }
            const auto endian{order == "big" ? Endianness::Big :
                              order == "little" ? Endianness::Little : Endianness::Native};
            ScalarFormat mode{};
            auto fractional{option<std::size_t>(d, "fractionalBits")};
            if (fractional && format != "fixed") {
                throw std::invalid_argument("Fractional bits require a fixed-point representation");
            }
            if (format == "signed" || format == "char" || format == "ones-complement" || format == "sign-magnitude") {
                mode = format == "char" ? ScalarFormat::Character : ScalarFormat::Signed;
                const auto encoding{format == "ones-complement" ? IntegerEncoding::OnesComplement :
                                    format == "sign-magnitude" ? IntegerEncoding::SignMagnitude :
                                                                 IntegerEncoding::TwosComplement};
                if (width > 64 && encoding != IntegerEncoding::TwosComplement) {
                    throw std::invalid_argument("Signed encoding supports at most 64 bits");
                }
                builder.signedType().representation<IntegerRepresentation>(encoding, endian);
            } else if (format == "unsigned") {
                if (width > 63) {
                    throw std::invalid_argument("Unsigned scalar width must be between 1 and 63");
                }
                mode = ScalarFormat::Unsigned;
                builder.unsignedType().representation<IntegerRepresentation>(IntegerEncoding::PureBinary, endian);
            } else if (format == "float") {
                if (width != 32 && width != 64) {
                    throw std::invalid_argument("Floating scalar width must be 32 or 64");
                }
                mode = ScalarFormat::Floating;
                builder.representation<FloatingPointRepresentation>(width == 32 ? 8 : 11, width == 32 ? 24 : 53, endian);
            } else if (format == "fixed") {
                if (width > 53 || fractional >= width) {
                    throw std::invalid_argument("Fixed-point width must be at most 53 bits and fraction smaller than width");
                }
                mode = ScalarFormat::Fixed;
                builder.signedType().representation<FixedPointRepresentation>(fractional, endian);
            } else if (format == "bool") {
                mode = ScalarFormat::Boolean;
            } else if (format == "text") {
                mode = ScalarFormat::Text;
            } else if (format != "opaque") {
                throw std::invalid_argument("Unknown primitive representation " + format);
            }
            builder.extension<ScalarSemantics>(ScalarSemantics{mode, fractional}).commit();
        },
        {{"bits", bits}, {"size", bits / 8 + (bits % 8 != 0)}, {"alignmentBits", alignmentBits},
         {"representation", std::move(format)}, {"fractionalBits", fractionalBits}, {"byteOrder", std::move(byteOrder)}});
}

Feature literalSuffixFeature(std::string suffix, std::string type, std::string literalKind) {
    if (suffix.size() < 2 || suffix.front() != '_' || !std::all_of(suffix.begin(), suffix.end(), [](unsigned char ch) {
            return std::isalnum(ch) || ch == '_';
        }) || !(std::isalpha(static_cast<unsigned char>(suffix[1])) || suffix[1] == '_')) {
        throw std::invalid_argument("Invalid literal suffix");
    }
    const auto id{"literal.suffix." + literalKind + "." + suffix};
    return contribution(id, {"literal." + literalKind, type}, [](BuildContext &c, const Descriptor &d) {
        const auto &primitive{c.types().requirePrimitive(option<std::string>(d, "target"))};
        auto info{scalarInfo(primitive)};
        auto kind{option<std::string>(d, "kind")};
        if ((kind != "int" && kind != "float" && kind != "string") ||
            (kind == "int" && info.format != ScalarFormat::Signed && info.format != ScalarFormat::Unsigned &&
             info.format != ScalarFormat::Floating && info.format != ScalarFormat::Fixed) ||
            (kind == "float" && info.format != ScalarFormat::Floating && info.format != ScalarFormat::Fixed) ||
            (kind == "string" && info.format != ScalarFormat::Text)) {
            throw std::invalid_argument("Literal suffix is incompatible with its target representation");
        }
        assets::atomic::LiteralInfo literal{};
        literal.id = literal.nodeKind = d.name();
        c.types().bindLiteral(literal, primitive.id);
    }, {{"target", type}, {"kind", literalKind}, {"suffix", std::move(suffix)}});
}

namespace {

void bindRoleLiteral(BuildContext &c, const assets::atomic::LiteralInfo &info, TypeRole role,
                     std::string kind = {}) {
    c.types().bindLiteral(info, [&c, role, kind](const ast::Node &node) {
        if (auto suffix{node.metadata().get<std::string>("suffix")}; suffix && !suffix->empty()) {
            assets::atomic::LiteralInfo binding{};
            binding.id = binding.nodeKind = "literal.suffix." + kind + "." + *suffix;
            auto id{c.types().resolveLiteral(binding, *ast::Node::make(binding.nodeKind))};
            if (!id) {
                throw std::invalid_argument("Unexpected literal suffix " + *suffix);
            }
            return *id;
        }
        return assets::types::TypeId{c.role(role)};
    });
}

void literal(BuildContext &c, std::string key, std::string type, assets::atomic::LiteralInfo binding = {}) {
    auto &e{c.engine()};
    e.setStartDomain(domain);
    e.prefix<Expr>(domain, std::move(key), [&c, type, binding](Cursor &p) {
        auto &t{p.advance()};
        auto selected{type};
        if (!binding.id.empty()) {
            auto ast{ast::Node::make(binding.nodeKind)};
            ast->metadata().set("text", t.text);
            if (!t.suffix.empty()) {
                ast->metadata().set("suffix", t.suffix);
            }
            auto result{c.types().resolveLiteral(binding, *ast)};
            if (!result) {
                throw std::invalid_argument("Missing literal binding " + binding.id);
            }
            selected = result->name;
        }
        return node(Form::Literal, selected, {}, t.text);
    });
}

} // namespace

namespace {

Feature standardType(TypeRole role, std::string name, std::size_t width, std::string format) {
    auto feature{primitiveFeature(std::move(name), width, width, format)};
    feature.install = [role, format, install = feature.install](BuildContext &c, const Descriptor &d) {
        if (option<std::string>(d, "representation") != format) {
            throw std::invalid_argument("Incompatible representation for default type " + d.name());
        }
        install(c, d);
        c.bindRole(role, d.name());
    };
    return feature;
}

} // namespace

Feature integerFeature() {
    return standardType(TypeRole::Integer, "int", 32, "signed");
}

Feature floatFeature() {
    auto feature{standardType(TypeRole::Real, "float", 64, "float")};
    auto install{feature.install};
    feature.install = [install](BuildContext &c, const Descriptor &d) {
        install(c, d);
        c.types().registerAlias("double", assets::types::TypeId{d.name()});
    };
    return feature;
}

Feature booleanFeature() {
    return standardType(TypeRole::Truth, "bool", 8, "bool");
}

Feature characterFeature() {
    return standardType(TypeRole::Character, "char", 8, "char");
}

Feature stringFeature() {
    return standardType(TypeRole::Text, "string", sizeof(void *) * 8, "text");
}

Feature voidFeature() {
    return contribution("void", {}, [](BuildContext &c, const Descriptor &d) {
        c.intrinsic(TypeKind::Void, d.name(), d.name());
    });
}

Feature nativeHandleFeature() {
    auto feature{standardType(TypeRole::Handle, "handle", sizeof(void *) * 8, "opaque")};
    auto install{feature.install};
    feature.install = [install](BuildContext &c, const Descriptor &d) {
        install(c, d);
        for (auto alias : {"Language", "Feature", "Handle"}) {
            c.types().registerAlias(alias, assets::types::TypeId{d.name()});
        }
    };
    return feature;
}

Feature pointerFeature() {
    return standardType(TypeRole::Pointer, "pointer", sizeof(void *) * 8, "opaque");
}

Feature arrayFeature() {
    return contribution("array", {"scope"});
}

Feature functionTypeFeature() {
    return contribution("functionType", {"scope"}, [](BuildContext &c, const Descriptor &d) {
        c.intrinsic(TypeKind::Function, "function", d.name());
    });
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

Feature typeAliasFeature(std::string name, std::string target) {
    auto root{target.substr(0, target.find('*'))};
    if (root.empty() || target.find_first_not_of('*', root.size()) != std::string::npos) {
        throw std::invalid_argument("Invalid alias target " + target);
    }
    Dependencies deps{"typedef", root};
    if (target.ends_with('*')) {
        deps.push_back("pointer");
    }
    auto descriptor{std::make_shared<Config>(name, Options{{"target", target}})};
    descriptor->provides("user.type." + name).provides("user.alias." + name);
    return {descriptor, std::move(deps), [target](BuildContext &c, const Descriptor &d) {
        if (option<std::string>(d, "target") != target) {
            throw std::invalid_argument("Replace the alias to change its target");
        }
        auto storage{target.ends_with('*') ? c.role(TypeRole::Pointer) : target};
        c.types().registerAlias(d.name(), assets::types::TypeId{storage});
    }};
}

Feature integerLiteralFeature() {
    return contribution("literal.int", {"int"}, [](BuildContext &c, const Descriptor &) {
        c.atomic().integer();
        bindRoleLiteral(c, c.atomic().literals().back(), TypeRole::Integer, "int");
        literal(c, "$int", "int", c.atomic().literals().back());
    });
}

Feature floatLiteralFeature() {
    return contribution("literal.float", {"float"}, [](BuildContext &c, const Descriptor &) {
        c.atomic().floating();
        bindRoleLiteral(c, c.atomic().literals().back(), TypeRole::Real, "float");
        literal(c, "$float", "float", c.atomic().literals().back());
    });
}

Feature stringLiteralFeature() {
    return contribution("literal.string", {"string"}, [](BuildContext &c, const Descriptor &) {
        c.atomic().stringLiteral();
        bindRoleLiteral(c, c.atomic().literals().back(), TypeRole::Text, "string");
        literal(c, "$string", "string", c.atomic().literals().back());
    });
}

Feature booleanLiteralFeature() {
    return contribution("literal.bool", {"bool"}, [](BuildContext &c, const Descriptor &) {
        c.atomic().boolean();
        bindRoleLiteral(c, c.atomic().literals().back(), TypeRole::Truth);
        literal(c, "true", "bool", c.atomic().literals().back());
        literal(c, "false", "bool", c.atomic().literals().back());
    });
}

Feature nullLiteralFeature() {
    return contribution("literal.null", {"pointer"}, [](BuildContext &c, const Descriptor &d) {
        c.intrinsic(TypeKind::Null, "null", d.name());
        for (auto token : {"null", "nullptr"}) {
            c.engine().ensureKeyword(token);
            literal(c, token, "null");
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
        assets::atomic::LiteralInfo info{};
        info.id = info.nodeKind = "literal.char";
        bindRoleLiteral(c, info, TypeRole::Character);
        literal(c, "nc.char", "char", info);
    });
}

} // namespace qilarium::language::features
