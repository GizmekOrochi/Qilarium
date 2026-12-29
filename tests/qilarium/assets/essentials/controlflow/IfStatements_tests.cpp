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
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    qilarium::assets::essentials::EssentialsController essentials{engine};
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
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    qilarium::assets::essentials::EssentialsController essentials{engine};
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
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    qilarium::assets::essentials::EssentialsController essentials{engine};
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
