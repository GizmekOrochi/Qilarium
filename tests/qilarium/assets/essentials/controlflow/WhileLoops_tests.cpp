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

TEST(WhileLoopsFeature, InfoReturnsCorrectMetadata) {
    WhileLoopsFeature feature{};
    EssentialInfo info{feature.info()};

    CHECK(info.id == "essentials.controlflow.while");
    CHECK(info.version == "0.1.0");
    CHECK(info.description == "While loops");
    CHECK(info.nodeKinds.size() == 1);
    CHECK(info.nodeKinds[0] == "WhileStatement");
}

TEST(ControlFlow, WhileLoopExecutes) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    let value = 0;

    while value < 5 {
        value = value + 1;
    }

    return value;
}
)")};

    engine.validate(*program);
    CHECK(engine.eval(*program).asInt() == 5);
}

TEST(ControlFlow, WhileReturnStopsLoop) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    while true {
        return 42;
    }

    return 0;
}
)")};

    engine.validate(*program);
    CHECK(engine.eval(*program).asInt() == 42);
}

TEST(ControlFlow, WhileMaximumIterationCountThrows) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.boolean();

    qilarium::assets::essentials::EssentialsControllerOptions options{};
    options.controlFlow.maxLoopIterations = 3;
    qilarium::assets::essentials::EssentialsController essentials{engine, options};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    while true {
    }
}
)")};

    CHECK(throwsRuntimeError([&]() { engine.eval(*program); }));
}

TEST(ControlFlow, ZeroLoopLimitDisablesWhileGuard) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    qilarium::assets::essentials::EssentialsControllerOptions options{};
    options.controlFlow.maxLoopIterations = 0;
    qilarium::assets::essentials::EssentialsController essentials{engine, options};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    let value = 0;

    while value < 5 {
        value = value + 1;
    }

    return value;
}
)")};

    CHECK(engine.eval(*program).asInt() == 5);
}

TEST(ControlFlow, WhilePropagatesLanguageDefinedControlSignal) {
    EngineController engine{};
    qilarium::assets::essentials::EssentialsControllerOptions options{};
    options.controlFlow.maxLoopIterations = 3;
    qilarium::assets::essentials::EssentialsController essentials{engine, options};
    essentials.use(qilarium::assets::essentials::controlflow::whileLoops());

    int stops{};
    const qilarium::ids::ControlSignalKind stopSignal{"test.stop"};
    engine.expression("Always", [](const qilarium::ast::Node &, qilarium::runtime::RuntimeContext &) {
        return qilarium::runtime::Value::boolean(true);
    });
    engine.statement(
        "Stop", [&stops, stopSignal](const qilarium::ast::Node &, qilarium::runtime::RuntimeContext &context) {
            ++stops;
            context.signal({stopSignal, qilarium::runtime::Value::voidValue()});
        });

    auto loop{qilarium::ast::Node::make("WhileStatement")};
    loop->set("condition", qilarium::ast::Node::make("Always"));
    loop->set("body", qilarium::ast::Node::make("Stop"));

    qilarium::runtime::RuntimeContext context{engine.runtime()};
    context.exec(*loop);

    CHECK_EQ(stops, 1);
    CHECK(context.hasSignal(stopSignal));
}

} // namespace
