#include "tester.hpp"

#include "qilarium/assets/atomic/AtomicController.hpp"
#include "qilarium/assets/essentials/EssentialsController.hpp"
#include "qilarium/assets/essentials/functions/FunctionMain.hpp"
#include "qilarium/engine/EngineController.hpp"

namespace {

using qilarium::assets::essentials::EssentialInfo;
using qilarium::assets::essentials::functions::FunctionMainFeature;
using qilarium::controllers::EngineController;

TEST(FunctionMainFeature, InfoReturnsCorrectMetadata) {
    FunctionMainFeature feature{};
    EssentialInfo info{feature.info()};

    CHECK(info.id == "essentials.functions.main");
    CHECK(info.version == "0.1.0");
    CHECK(info.description == "Program entry point");
    CHECK(info.nodeKinds.empty());
    CHECK(info.traits.empty());
    CHECK(info.capabilities.size() == 1);
    CHECK(info.capabilities[0] == "function.entry");
    CHECK(info.requirements.empty());
}

TEST(FunctionMainFeature, PackContainsFeature) {
    auto pack{qilarium::assets::essentials::functions::functionMain()};

    CHECK(pack.features.size() == 1);
    CHECK(pack.features[0]->info().id == "essentials.functions.main");
}

TEST(FunctionMainFeature, InstallsDefaultEntryPoint) {
    EngineController engine{};
    qilarium::assets::essentials::EssentialsController essentials{engine};

    essentials.use(qilarium::assets::essentials::functions::functionMain());

    CHECK(essentials.functionRegistry().entryPoint() == "main");
}

TEST(FunctionMainFeature, InstallsConfiguredEntryPoint) {
    EngineController engine{};
    qilarium::assets::essentials::EssentialsControllerOptions options{};
    options.functions.mainFunctionName = "start";
    qilarium::assets::essentials::EssentialsController essentials{engine, options};

    essentials.use(qilarium::assets::essentials::functions::functionMain());

    CHECK(essentials.functionRegistry().entryPoint() == "start");
}

TEST(FunctionMainFeature, ConfiguredEntryPointExecutes) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsControllerOptions options{};
    options.functions.mainFunctionName = "start";
    qilarium::assets::essentials::EssentialsController essentials{engine, options};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func start() {
    return 42;
}
)")};

    engine.validate(*program);
    CHECK(engine.eval(*program).asInt() == 42);
}

} // namespace
