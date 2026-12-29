#include "tester.hpp"
#include "qilarium/assets/atomic/AtomicController.hpp"
#include "qilarium/assets/essentials/EssentialsController.hpp"
#include "qilarium/engine/EngineController.hpp"

#include <stdexcept>
#include <string>

namespace {

struct Language {
    qilarium::controllers::EngineController engine{};
    qilarium::assets::atomic::AtomicController atoms{engine};
    qilarium::assets::essentials::EssentialsController statements{engine};

    Language() {
        atoms.standardCore();
        statements.installStandardCore();
    }

    qilarium::runtime::Value run(const std::string &text) {
        const auto root{engine.parse(text)};
        engine.validate(*root);
        return engine.eval(*root);
    }

    bool rejectsSyntax(const std::string &text) {
        try {
            engine.parse(text);
        } catch (const std::runtime_error &) {
            return true;
        }
        return false;
    }
};

TEST(EssentialsSyntax, ClosingParenthesisInStringIsAnArgument) {
    Language lang{};
    CHECK(lang.run(R"nc(func id(s) { return s; } return id(")");)nc").toString() == ")");
}

TEST(EssentialsSyntax, QuotedSemicolonIsAReturnValue) {
    Language lang{};
    CHECK(lang.run(R"nc(return ";";)nc").toString() == ";");
}

TEST(EssentialsSyntax, QuotedKeywordsAndBracesAreExpressions) {
    Language lang{};
    CHECK(lang.run(R"nc({ "return"; "}"; "if"; } return 42;)nc").asInt() == 42);
}

TEST(EssentialsSyntax, QuotedOperatorCannotCombineOperands) {
    Language lang{};
    CHECK(lang.rejectsSyntax(R"nc(return 1 "+" 2;)nc"));
    CHECK(lang.run(R"nc(return "+";)nc").toString() == "+");
    CHECK(lang.run("return 1 + 2;").asInt() == 3);
}

TEST(EssentialsSyntax, QuotedPunctuationCannotReplaceSyntax) {
    Language lang{};
    CHECK(lang.rejectsSyntax(R"nc(let x "=" 42;)nc"));
    CHECK(lang.rejectsSyntax(R"nc(f(1 "," 2);)nc"));
    CHECK(lang.rejectsSyntax(R"nc(f(1 ")";)nc"));
    CHECK(lang.rejectsSyntax(R"nc(return 1 ";")nc"));
}

TEST(EssentialsFunctions, EntryPointFollowsRegistryAtEvaluation) {
    Language lang{};
    const auto root{lang.engine.parse("func main() { return 7; } func start() { return 42; }")};
    CHECK(lang.engine.eval(*root).asInt() == 7);
    lang.statements.functionRegistry().entryPoint("start");
    CHECK(lang.engine.eval(*root).asInt() == 42);
    lang.statements.functionRegistry().entryPoint("main");
    CHECK(lang.engine.eval(*root).asInt() == 7);
}

TEST(EssentialsFunctions, DuplicateParameterCannotSilentlyDiscardAnArgument) {
    Language lang{};
    bool rejected{};
    try {
        lang.run("func f(a, a) { return a; } return f(1, 2);");
    } catch (const std::runtime_error &e) {
        rejected = std::string(e.what()).find("duplicate parameter 'a'") != std::string::npos;
    }
    CHECK(rejected);
    CHECK(lang.run("func f(a, b) { return a + b; } return f(40, 2);").asInt() == 42);
}

} // namespace
