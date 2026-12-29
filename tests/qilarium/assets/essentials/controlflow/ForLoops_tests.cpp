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

TEST(ForLoopsFeature, InfoReturnsCorrectMetadata) {
    ForLoopsFeature feature{};
    EssentialInfo info{feature.info()};

    CHECK(info.id == "essentials.controlflow.for");
    CHECK(info.version == "0.1.0");
    CHECK(info.description == "For loops");
    CHECK(info.nodeKinds.size() == 1);
    CHECK(info.nodeKinds[0] == "ForStatement");
}

TEST(ControlFlow, ForLoopExecutes) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    let sum = 0;

    for(i = 0; i < 5; i = i + 1) {
        sum = sum + i;
    }

    return sum;
}
)")};

    engine.validate(*program);
    CHECK(engine.eval(*program).asInt() == 10);
}

TEST(ControlFlow, ForWithoutInitializerExecutes) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    let i = 0;

    for(; i < 5; i = i + 1) {
    }

    return i;
}
)")};

    CHECK(engine.eval(*program).asInt() == 5);
}

TEST(ControlFlow, ForWithoutConditionExecutesUntilReturn) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    for(i = 0; ; i = i + 1) {
        if i == 5 {
            return i;
        }
    }
}
)")};

    CHECK(engine.eval(*program).asInt() == 5);
}

TEST(ControlFlow, ForWithoutStepExecutes) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.standardCore();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    let i = 0;

    for(i = 0; i < 5; ) {
        i = i + 1;
    }

    return i;
}
)")};

    CHECK(engine.eval(*program).asInt() == 5);
}

TEST(ControlFlow, ForMaximumIterationCountThrows) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsControllerOptions options{};
    options.controlFlow.maxLoopIterations = 3;
    qilarium::assets::essentials::EssentialsController essentials{engine, options};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    for(i = 0; ; i = i) {
    }
}
)")};

    CHECK(throwsRuntimeError([&]() { engine.eval(*program); }));
}

TEST(ControlFlow, ForPropagatesLanguageDefinedControlSignal) {
    EngineController engine{};
    qilarium::assets::essentials::EssentialsControllerOptions options{};
    options.controlFlow.maxLoopIterations = 3;
    qilarium::assets::essentials::EssentialsController essentials{engine, options};
    essentials.use(qilarium::assets::essentials::controlflow::forLoops());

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

    auto loop{qilarium::ast::Node::make("ForStatement")};
    loop->set("condition", qilarium::ast::Node::make("Always"));
    loop->set("body", qilarium::ast::Node::make("Stop"));

    qilarium::runtime::RuntimeContext context{engine.runtime()};
    context.exec(*loop);

    CHECK_EQ(stops, 1);
    CHECK(context.hasSignal(stopSignal));
}

} // namespace
