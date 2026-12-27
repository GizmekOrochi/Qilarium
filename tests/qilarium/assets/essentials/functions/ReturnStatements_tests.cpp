#include "tester.hpp"

#include "qilarium/assets/atomic/AtomicController.hpp"
#include "qilarium/assets/essentials/EssentialsController.hpp"
#include "qilarium/assets/essentials/functions/ReturnStatements.hpp"
#include "qilarium/engine/EngineController.hpp"

namespace {

using qilarium::assets::essentials::EssentialInfo;
using qilarium::assets::essentials::functions::ReturnStatementsFeature;
using qilarium::controllers::EngineController;

TEST(ReturnStatementsFeature, InfoReturnsCorrectMetadata) {
    ReturnStatementsFeature feature{};
    EssentialInfo info{feature.info()};

    CHECK(info.id == "essentials.functions.return");
    CHECK(info.version == "0.1.0");
    CHECK(info.description == "Return statements");
    CHECK(info.nodeKinds.size() == 1);
    CHECK(info.nodeKinds[0] == "ReturnStatement");
}

TEST(ReturnStatementsFeature, PackContainsFeature) {
    auto pack{qilarium::assets::essentials::functions::returnStatements()};

    CHECK(pack.features.size() == 1);
    CHECK(pack.features[0]->info().id == "essentials.functions.return");
}

TEST(ReturnStatementsFeature, ReturnValueExecutes) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    return 42;
}
)")};

    engine.validate(*program);
    CHECK(engine.eval(*program).asInt() == 42);
}

TEST(ReturnStatementsFeature, EmptyReturnProducesVoid) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    return;
}
)")};

    engine.validate(*program);
    CHECK(engine.eval(*program).toString() == "void");
}

TEST(ReturnStatementsFeature, CustomSyntaxExecutes) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsControllerOptions options{};
    options.functions.returnKeyword = "give";
    options.functions.returnNodeKind = "GiveStatement";
    options.functions.valueField = "result";
    qilarium::assets::essentials::EssentialsController essentials{engine, options};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    give 42;
}
)")};

    engine.validate(*program);
    CHECK(engine.eval(*program).asInt() == 42);
}

} // namespace
