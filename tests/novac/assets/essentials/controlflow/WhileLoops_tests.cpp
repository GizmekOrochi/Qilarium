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
    novac::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    novac::assets::essentials::EssentialsController essentials{engine};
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
    novac::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    novac::assets::essentials::EssentialsController essentials{engine};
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
    novac::assets::atomic::AtomicController atomics{engine};
    atomics.boolean();

    novac::assets::essentials::EssentialsControllerOptions options{};
    options.controlFlow.maxLoopIterations = 3;
    novac::assets::essentials::EssentialsController essentials{engine, options};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    while true {
    }
}
)")};

    CHECK(throwsRuntimeError([&]() {engine.eval(*program);}));
}

TEST(ControlFlow, ZeroLoopLimitDisablesWhileGuard) {
    EngineController engine{};
    novac::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    novac::assets::essentials::EssentialsControllerOptions options{};
    options.controlFlow.maxLoopIterations = 0;
    novac::assets::essentials::EssentialsController essentials{engine, options};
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
    novac::assets::essentials::EssentialsControllerOptions options{};
    options.controlFlow.maxLoopIterations = 3;
    novac::assets::essentials::EssentialsController essentials{engine, options};
    essentials.use(novac::assets::essentials::controlflow::whileLoops());

    int stops{};
    const novac::ids::ControlSignalKind stopSignal{"test.stop"};
    engine.expression("Always", [](const novac::ast::Node &, novac::runtime::RuntimeContext &) {
        return novac::runtime::Value::boolean(true);
    });
    engine.statement("Stop", [&stops, stopSignal](const novac::ast::Node &, novac::runtime::RuntimeContext &context) {
        ++stops;
        context.signal({stopSignal, novac::runtime::Value::voidValue()});
    });

    auto loop{novac::ast::Node::make("WhileStatement")};
    loop->set("condition", novac::ast::Node::make("Always"));
    loop->set("body", novac::ast::Node::make("Stop"));

    novac::runtime::RuntimeContext context{engine.runtime()};
    context.exec(*loop);

    CHECK_EQ(stops, 1);
    CHECK(context.hasSignal(stopSignal));
}
} // namespace
