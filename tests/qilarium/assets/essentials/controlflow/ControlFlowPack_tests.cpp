#include "tester.hpp"

#include "qilarium/assets/atomic/AtomicController.hpp"
#include "qilarium/assets/essentials/EssentialsController.hpp"
#include "qilarium/assets/essentials/controlflow/ForLoops.hpp"
#include "qilarium/assets/essentials/controlflow/IfStatements.hpp"
#include "qilarium/assets/essentials/controlflow/WhileLoops.hpp"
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
using qilarium::assets::essentials::controlflow::ForLoopsFeature;
using qilarium::assets::essentials::controlflow::IfStatementsFeature;
using qilarium::assets::essentials::controlflow::WhileLoopsFeature;
using qilarium::controllers::EngineController;

TEST(ControlFlow, IndividualPacksContainExpectedFeatures) {
    auto ifPack{qilarium::assets::essentials::controlflow::ifStatements()};
    auto whilePack{qilarium::assets::essentials::controlflow::whileLoops()};
    auto forPack{qilarium::assets::essentials::controlflow::forLoops()};

    CHECK(ifPack.features.size() == 1);
    CHECK(whilePack.features.size() == 1);
    CHECK(forPack.features.size() == 1);
    CHECK(ifPack.features[0]->info().id == "essentials.controlflow.if");
    CHECK(whilePack.features[0]->info().id == "essentials.controlflow.while");
    CHECK(forPack.features[0]->info().id == "essentials.controlflow.for");
}

TEST(ControlFlow, StandardPackContainsAllFeatures) {
    auto pack{qilarium::assets::essentials::controlflow::standard()};

    CHECK(pack.features.size() == 3);
    CHECK(pack.features[0]->info().id == "essentials.controlflow.if");
    CHECK(pack.features[1]->info().id == "essentials.controlflow.while");
    CHECK(pack.features[2]->info().id == "essentials.controlflow.for");
}

TEST(ControlFlow, CustomKeywordsExecute) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    qilarium::assets::essentials::EssentialsControllerOptions options{};
    options.controlFlow.ifKeyword = "when";
    options.controlFlow.elseKeyword = "otherwise";
    options.controlFlow.whileKeyword = "repeatwhile";
    options.controlFlow.forKeyword = "repeatfor";
    qilarium::assets::essentials::EssentialsController essentials{engine, options};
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
