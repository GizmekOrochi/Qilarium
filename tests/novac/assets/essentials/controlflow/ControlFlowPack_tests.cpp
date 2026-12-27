#include "tester.hpp"

#include "novac/assets/atomic/AtomicController.hpp"
#include "novac/assets/essentials/EssentialsController.hpp"
#include "novac/assets/essentials/controlflow/ForLoops.hpp"
#include "novac/assets/essentials/controlflow/IfStatements.hpp"
#include "novac/assets/essentials/controlflow/WhileLoops.hpp"
#include "novac/engine/EngineController.hpp"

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

using novac::assets::essentials::EssentialInfo;
using novac::assets::essentials::controlflow::ForLoopsFeature;
using novac::assets::essentials::controlflow::IfStatementsFeature;
using novac::assets::essentials::controlflow::WhileLoopsFeature;
using novac::controllers::EngineController;

TEST(ControlFlow, IndividualPacksContainExpectedFeatures) {
    auto ifPack{novac::assets::essentials::controlflow::ifStatements()};
    auto whilePack{novac::assets::essentials::controlflow::whileLoops()};
    auto forPack{novac::assets::essentials::controlflow::forLoops()};

    CHECK(ifPack.features.size() == 1);
    CHECK(whilePack.features.size() == 1);
    CHECK(forPack.features.size() == 1);
    CHECK(ifPack.features[0]->info().id == "essentials.controlflow.if");
    CHECK(whilePack.features[0]->info().id == "essentials.controlflow.while");
    CHECK(forPack.features[0]->info().id == "essentials.controlflow.for");
}

TEST(ControlFlow, StandardPackContainsAllFeatures) {
    auto pack{novac::assets::essentials::controlflow::standard()};

    CHECK(pack.features.size() == 3);
    CHECK(pack.features[0]->info().id == "essentials.controlflow.if");
    CHECK(pack.features[1]->info().id == "essentials.controlflow.while");
    CHECK(pack.features[2]->info().id == "essentials.controlflow.for");
}

TEST(ControlFlow, CustomKeywordsExecute) {
    EngineController engine{};
    novac::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    novac::assets::essentials::EssentialsControllerOptions options{};
    options.controlFlow.ifKeyword = "when";
    options.controlFlow.elseKeyword = "otherwise";
    options.controlFlow.whileKeyword = "repeatwhile";
    options.controlFlow.forKeyword = "repeatfor";
    novac::assets::essentials::EssentialsController essentials{engine, options};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    let result = 0;

    when true {
        result = 40;
    } otherwise {
        result = 1;
    }

    repeatfor(i = 0; i < 2; i = i + 1) {
        result = result + 1;
    }

    return result;
}
)")};

    CHECK(engine.eval(*program).asInt() == 42);
}
} // namespace
