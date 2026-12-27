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

TEST(IfStatementsFeature, InfoReturnsCorrectMetadata) {
    IfStatementsFeature feature{};
    EssentialInfo info{feature.info()};

    CHECK(info.id == "essentials.controlflow.if");
    CHECK(info.version == "0.1.0");
    CHECK(info.description == "If and else statements");
    CHECK(info.nodeKinds.size() == 1);
    CHECK(info.nodeKinds[0] == "IfStatement");
}

TEST(ControlFlow, IfTrueBranchExecutes) {
    EngineController engine{};
    novac::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    novac::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    let result = 0;

    if true {
        result = 42;
    } else {
        result = 1;
    }

    return result;
}
)")};

    engine.validate(*program);
    CHECK(engine.eval(*program).asInt() == 42);
}

TEST(ControlFlow, IfFalseBranchExecutes) {
    EngineController engine{};
    novac::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    novac::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    let result = 0;

    if false {
        result = 1;
    } else {
        result = 42;
    }

    return result;
}
)")};

    engine.validate(*program);
    CHECK(engine.eval(*program).asInt() == 42);
}

TEST(ControlFlow, IfFalseWithoutElseDoesNothing) {
    EngineController engine{};
    novac::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    novac::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    let result = 42;

    if false {
        result = 1;
    }

    return result;
}
)")};

    engine.validate(*program);
    CHECK(engine.eval(*program).asInt() == 42);
}
} // namespace
