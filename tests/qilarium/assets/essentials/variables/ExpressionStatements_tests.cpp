#include "tester.hpp"

#include "qilarium/assets/atomic/AtomicController.hpp"
#include "qilarium/assets/essentials/EssentialsController.hpp"
#include "qilarium/assets/essentials/variables/ExpressionStatements.hpp"
#include "qilarium/engine/EngineController.hpp"

namespace {

template <typename Fn>
bool throwsRuntimeError(Fn &&fn) {
    try {
        fn();
    } catch (const std::runtime_error &) {
        return true;
    } catch (...) {
        return false;
    }
    return false;
}

using qilarium::assets::essentials::EssentialInfo;
using qilarium::assets::essentials::variables::ExpressionStatementsFeature;
using qilarium::controllers::EngineController;

TEST(ExpressionStatementsFeature, InfoReturnsCorrectMetadata) {
    ExpressionStatementsFeature feature{};
    EssentialInfo info{feature.info()};

    CHECK(info.id == "essentials.variables.expression-statements");
    CHECK(info.version == "0.1.0");
    CHECK(info.description == "Expression statements");
    CHECK(info.nodeKinds.size() == 1);
    CHECK(info.nodeKinds[0] == "ExpressionStatement");
}

TEST(ExpressionStatementsFeature, PackContainsFeature) {
    auto pack{qilarium::assets::essentials::variables::expressionStatements()};

    CHECK(pack.features.size() == 1);
    CHECK(pack.features[0]->info().id == "essentials.variables.expression-statements");
}

TEST(ExpressionStatementsFeature, IntegerExpressionExecutes) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installProgram();
    essentials.installExpressionStatements();

    const auto program{engine.parse("42;")};
    engine.validate(*program);

    CHECK(engine.eval(*program).toString() == "void");
}

TEST(ExpressionStatementsFeature, MissingSemicolonIsRejected) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installProgram();
    essentials.installExpressionStatements();

    CHECK(throwsRuntimeError([&]() { (void)engine.parse("42"); }));
}

TEST(ExpressionStatementsFeature, CustomSyntaxExecutes) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsControllerOptions options{};
    options.core.expressionStatementNodeKind = "EvalStatement";
    options.core.expressionField = "payload";
    options.core.semicolonToken = "!";

    qilarium::assets::essentials::EssentialsController essentials{engine, options};
    essentials.installProgram();
    essentials.installExpressionStatements();

    const auto program{engine.parse("42!")};
    engine.validate(*program);
    CHECK(engine.eval(*program).toString() == "void");
}

} // namespace
