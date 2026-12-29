#include "tester.hpp"

#include <Qilarium.hpp>
#include <limits>
#include <optional>
#include <string>

namespace {

using namespace qilarium;
using controllers::EngineController;
using ids::TokenKind;
using parser::Associativity;
using parser::Parser;
using parser::ParserContext;
using parser::ParserRegistry;
using registry::RegisterStatus;
using token::Token;

int number(ParserContext &c) {
    return std::stoi(c.advance().text);
}

int add(ParserContext &, int left, const Token &, int right) {
    return left + right;
}

int twice(ParserContext &, int value, const Token &) {
    return 2 * value;
}

template <class F>
bool rejects(F fn) {
    try {
        fn();
    } catch (const std::runtime_error &) {
        return true;
    }
    return false;
}

template <class F>
std::string diagnosticCode(F fn) {
    try {
        fn();
    } catch (const diagnostics::DiagnosticException &e) {
        return e.diagnostic().code;
    }
    return {};
}

template <class Owner, class Fn>
concept CanRegisterIntInfix = requires(Owner &owner, Fn fn) { owner.template infix<int>("expr", "+", 10, fn); };
using BadOperands = int (*)(ParserContext &, std::string, const Token &, std::string);
using BadResult = std::string (*)(ParserContext &, int, const Token &, int);
static_assert(CanRegisterIntInfix<ParserRegistry, decltype(&add)>);
static_assert(CanRegisterIntInfix<EngineController, decltype(&add)>);
static_assert(!CanRegisterIntInfix<ParserRegistry, BadOperands>);
static_assert(!CanRegisterIntInfix<EngineController, BadResult>);
static_assert(!parser::DomainValue<std::unique_ptr<int>>);
static_assert(!parser::DomainValue<int &>);

} // namespace

TEST(TypedRules, EngineAndRegistryShareOneDomain) {
    EngineController engine{};
    engine.symbol("+");
    engine.symbol("!");
    const ids::ParseDomain domain{"expr"};
    CHECK(engine.prefix<int>(domain, "$int", number) == RegisterStatus::Inserted);
    CHECK(engine.parser().infix<int>("expr", "+", 10, add) == RegisterStatus::Inserted);
    CHECK(engine.postfix<int>(domain, "!", 20, twice) == RegisterStatus::Inserted);
    CHECK(engine.parseAs<int>("2 + 10!!", "expr") == 42);
    CHECK(rejects([&] { engine.infix<int>("expr", "+", 10, add); }));
}

TEST(TypedRules, CategoryKeysNeedNoCastsOrSeparateDeclaration) {
    controllers::EngineControllerOptions options{};
    options.startDomain = "expr";
    options.lexerDefaults = lexer::LexerDefaults::Empty;
    options.selectionPolicy = lexer::SelectionPolicy::LongestMatch;
    options.preprocessMode = controllers::PreprocessMode::Disabled;
    EngineController engine{options};
    engine.lexer().regex("number", TokenKind{"N"}, "[0-9]+");
    engine.lexer().literal("add", TokenKind{"PLUS"}, "+");
    engine.lexer().literal("double", TokenKind{"TWICE"}, "!");
    engine.infix<int>("expr", TokenKind{"PLUS"}, 10, Associativity::Left, add);
    engine.prefix<int>("expr", TokenKind{"N"}, number);
    engine.parser().postfix<int>("expr", TokenKind{"TWICE"}, 20, twice);
    CHECK(engine.parseAs<int>("40+1!") == 42);
}

TEST(TypedRules, TypedOperatorsPreserveAssociativity) {
    EngineController engine{};
    engine.symbol("-");
    engine.symbol("<");
    const auto subtract{[](ParserContext &, int a, const Token &, int b) { return a - b; }};
    engine.prefix<int>("left", "$int", number);
    engine.prefix<int>("right", "$int", number);
    engine.infix<int>("left", "-", 10, subtract);
    engine.infix<int>("right", "-", 10, Associativity::Right, subtract);
    engine.infix<int>("right", "<", 5, Associativity::None, add);
    CHECK(engine.parseAs<int>("8-3-1", "left") == 4);
    CHECK(engine.parseAs<int>("8-3-1", "right") == 6);
    CHECK(diagnosticCode([&] { engine.parseAs<int>("1<2<3", "right"); }) == "parser.non-associative");
}

TEST(TypedRules, AstCallbacksWorkWithTokenCategories) {
    lexer::LexerRegistry lexer{registry::DuplicatePolicy::Error, lexer::LexerDefaults::Empty};
    lexer.regex("n", TokenKind{"N"}, "[0-9]+");
    lexer.literal("twice", TokenKind{"TWICE"}, "!");
    ParserRegistry parser{};
    parser.prefix("expr", TokenKind{"N"}, [](ParserContext &c) {
        auto n{ast::Node::make("Number")};
        n->set("value", number(c));
        return n;
    });
    parser.postfix<ast::NodePtr>("expr", TokenKind{"TWICE"}, 20, [](ParserContext &, ast::NodePtr n, const Token &) {
        n->set("value", n->integer("value") * 2);
        return n;
    });
    const auto node{Parser{parser, "expr"}.parse(lexer::Lexer{lexer}.tokenize("21!"))};
    CHECK(node->integer("value") == 42);
}

TEST(TypedRules, RejectedFallbacksRewindAndZeroIsAValue) {
    EngineController engine{};
    const auto reject{[](ParserContext &c) -> std::optional<int> {
        c.advance();
        return std::nullopt;
    }};
    engine.prefixFallback<int>("n", "$int", reject);
    engine.prefix<int>("n", "$int", number);
    engine.fallback<int>("root", reject);
    engine.fallback<int>("root", [](ParserContext &c) { return c.parseAs<int>("n"); });
    CHECK(engine.parseAs<int>("0", "root") == 0);
    engine.rule<bool>("flag", "$int", [](ParserContext &c) {
        c.advance();
        return false;
    });
    CHECK(!engine.parseAs<bool>("0", "flag"));
}

TEST(TypedRules, DirectRuleChecksProgressAndExplicitEpsilon) {
    ParserRegistry parser{};
    const auto empty{[](ParserContext &) { return 0; }};
    parser.rule<int>("valid", TokenKind{"$end"}, empty, true);
    parser.rule<int>("stuck", TokenKind{"$end"}, empty);
    parser.rule<int>("reject", TokenKind{"$end"}, [](ParserContext &) { return std::nullopt; });
    CHECK((Parser{parser, "valid"}.parseAs<int>({}) == 0));
    CHECK(diagnosticCode([&] { Parser{parser, "stuck"}.parseValue({}); }) == "parser.no-progress");
    CHECK(diagnosticCode([&] { Parser{parser, "reject"}.parseValue({}); }) == "parser.rejected-rule");
}

TEST(TypedRules, ConflictingDomainTypesLeaveInstalledRulesAlone) {
    EngineController engine{};
    engine.prefix<int>("n", "$int", number);
    engine.parser().declareDomain<int>("n");
    CHECK(rejects([&] { engine.parser().declareDomain<std::string>("n"); }));
    CHECK(rejects([&] { engine.rule<double>("n", "float", [](ParserContext &) { return 0.0; }); }));
    CHECK(rejects([&] { engine.prefix("n", "ast", [](ParserContext &) { return ast::Node::make("N"); }); }));
    CHECK(engine.parseAs<int>("42", "n") == 42);
    CHECK(diagnosticCode([&] { engine.parseAs<std::string>("42", "n"); }) == "parser.result-type");
}

TEST(TypedRules, InvalidArgumentsDoNotReserveDomainTypes) {
    ParserRegistry p{};
    CHECK(rejects([&] { p.prefix<int>("", "$int", number); }));
    CHECK(rejects([&] { p.prefix<int>("x", TokenKind{""}, number); }));
    CHECK(rejects([&] { p.prefix<int>("x", "$int", {}); }));
    CHECK(rejects([&] { p.rule<int>("x", "", number); }));
    CHECK(rejects([&] { p.fallback<int>("x", {}); }));
    CHECK(rejects([&] { p.infix<int>("x", "+", -1, add); }));
    CHECK(rejects([&] { p.infix<int>("x", "+", 10, {}); }));
    CHECK(rejects([&] { p.postfix<int>("x", "!", std::numeric_limits<int>::max(), twice); }));
    CHECK(rejects([&] { p.postfix<int>("x", "!", 10, {}); }));
    CHECK(!p.hasEntry("x"));
    p.declareDomain<std::string>("x");
}

TEST(TypedRules, AmbiguousRegistrationsAreRejected) {
    ParserRegistry p{};
    p.prefix<int>("expr", TokenKind{"N"}, number);
    CHECK(rejects([&] { p.rule<int>("expr", TokenKind{"N"}, number); }));
    p.infix<int>("expr", TokenKind{"ADD"}, 10, add);
    CHECK(rejects([&] { p.postfix<int>("expr", TokenKind{"ADD"}, 20, twice); }));
    CHECK(rejects([&] { p.infix<int>("expr", "-", 10, Associativity::Right, add); }));
    p.postfix<int>("expr", "!", 20, twice);
    CHECK(rejects([&] { p.infix<int>("expr", "!", 30, add); }));
}

TEST(TypedRules, CompatibilityAdaptersShareKeysAndDuplicatePolicy) {
    ParserRegistry p{registry::DuplicatePolicy::Replace};
    const TokenKind end{"$end"};
    CHECK(rejects([&] { p.valueRule("x", end, [](auto &) -> parser::ParseResult { return 0; }, true); }));
    p.rule<int>("x", end, [](auto &) { return 1; }, true);
    CHECK(p.valueRule("x", end, [](auto &) -> parser::ParseResult { return 2; }, true) == RegisterStatus::Replaced);
    CHECK((Parser{p, "x"}.parseAs<int>({}) == 2));
    CHECK(p.rule<int>("x", end, [](auto &) { return 3; }, true) == RegisterStatus::Replaced);
    CHECK((Parser{p, "x"}.parseAs<int>({}) == 3));
    ParserRegistry ignored{registry::DuplicatePolicy::Ignore};
    ignored.rule<int>("x", end, [](auto &) { return 42; }, true);
    CHECK(ignored.rule<int>("x", end, [](auto &) { return 5; }) == RegisterStatus::Ignored);
    CHECK((Parser{ignored, "x"}.parseAs<int>({}) == 42));
}

TEST(TypedRules, GeneratedRulesRemainProtected) {
    parser::Grammar grammar{};
    grammar.start = "x";
    grammar.domain<int>("x");
    grammar.productions.push_back({"empty", "x", {}, [](auto &) { return 42; }});
    ParserRegistry p{registry::DuplicatePolicy::Replace};
    grammar.install(p);
    const auto other{[](auto &) { return 0; }};
    CHECK(rejects([&] { p.rule<int>("x", TokenKind{"$end"}, other, true); }));
    CHECK(rejects([&] {
        p.rule<int>(
            "x",
            "\x1f"
            "$end",
            other,
            true);
    }));
    CHECK((Parser{p, "x"}.parseAs<int>({}) == 42));
}

TEST(TypedRules, MutationDuringParsingFailsWithoutAddingADomain) {
    ParserRegistry p{};
    p.rule<int>(
        "current",
        TokenKind{"$end"},
        [&](ParserContext &) {
            p.prefix<int>("new", "$int", number);
            return 0;
        },
        true);
    CHECK(diagnosticCode([&] { Parser{p, "current"}.parseValue({}); }) == "parser.callback-error");
    CHECK(!p.hasEntry("new"));
    CHECK(!p.isParsing());
    p.declareDomain<std::string>("new");
}
