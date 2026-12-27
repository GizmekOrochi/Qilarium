#include "tester.hpp"

#include "qilarium/assets/atomic/AtomicController.hpp"
#include "qilarium/assets/essentials/EssentialsController.hpp"
#include "qilarium/assets/essentials/scopes/ScopedBlocks.hpp"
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
using qilarium::assets::essentials::scopes::ScopedBlocksFeature;
using qilarium::controllers::EngineController;

TEST(ScopedBlocksFeature, InfoReturnsCorrectMetadata) {
    ScopedBlocksFeature feature{};
    EssentialInfo info{feature.info()};

    CHECK(info.id == "essentials.scopes.blocks");
    CHECK(info.version == "0.1.0");
    CHECK(info.description == "Lexical scoped blocks");
    CHECK(info.nodeKinds.size() == 1);
    CHECK(info.nodeKinds[0] == "BlockStmt");
}

TEST(ScopedBlocksFeature, PackContainsFeature) {
    auto pack{qilarium::assets::essentials::scopes::scopedBlocks()};

    CHECK(pack.features.size() == 1);
    CHECK(pack.features[0] != nullptr);
    CHECK(pack.features[0]->info().id == "essentials.scopes.blocks");
}

TEST(ScopedBlocksFeature, StandardPackContainsFeature) {
    auto pack{qilarium::assets::essentials::scopes::standard()};

    CHECK(pack.features.size() == 1);
    CHECK(pack.features[0]->info().id == "essentials.scopes.blocks");
}

TEST(ScopedBlocksFeature, BlockExecutes) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installProgram();
    essentials.installScopedBlocks();
    essentials.installVariables();

    const auto program{engine.parse(R"(
{
    let x = 42;
}
)")};

    engine.validate(*program);
    CHECK(engine.eval(*program).toString() == "void");
}

TEST(ScopedBlocksFeature, LocalVariableDoesNotEscape) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installProgram();
    essentials.installScopedBlocks();
    essentials.installVariables();
    essentials.installExpressionStatements();

    const auto program{engine.parse(R"(
{
    let x = 42;
}

x;
)")};

    CHECK(throwsRuntimeError([&]() {engine.eval(*program);}));
}

TEST(ScopedBlocksFeature, UnterminatedBlockThrows) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installProgram();
    essentials.installScopedBlocks();
    essentials.installVariables();

    CHECK(throwsRuntimeError([&]() {
        (void)engine.parse(R"(
{
    let x = 42;
)");
    }));
}

TEST(ScopedBlocksFeature, ReturnStopsRemainingStatements) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    return 42;
    unknown;
}
)")};

    CHECK(engine.eval(*program).asInt() == 42);
}

TEST(ScopedBlocksFeature, CustomBlockSyntaxExecutes) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsControllerOptions options{};
    options.core.leftBraceToken = "[";
    options.core.rightBraceToken = "]";
    options.core.blockNodeKind = "Suite";
    options.core.statementsField = "items";
    qilarium::assets::essentials::EssentialsController essentials{engine, options};
    essentials.installProgram();
    essentials.installScopedBlocks();
    essentials.installVariables();

    const auto program{engine.parse(R"(
[
    let x = 42;
]
)")};

    engine.validate(*program);
    CHECK(engine.eval(*program).toString() == "void");
}

} // namespace

TEST(ScopedBlocksFeature, CustomControlSignalStopsRemainingStatements) {
    EngineController engine{};
    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installProgram();
    essentials.installScopedBlocks();

    int hits{};
    const qilarium::ids::ControlSignalKind stopSignal{"test.stop"};

    engine.keyword("stop");
    engine.node({"StopStmt", {}, {"stmt"}, {}});
    engine.parseRule("stmt", "stop", [](qilarium::parser::ParserContext &context) {
        context.consume("stop");
        return qilarium::ast::Node::make("StopStmt");
    });
    engine.statement("StopStmt", [stopSignal](const qilarium::ast::Node &, qilarium::runtime::RuntimeContext &context) {
        context.signal({stopSignal, qilarium::runtime::Value::voidValue()});
    });

    engine.keyword("hit");
    engine.node({"HitStmt", {}, {"stmt"}, {}});
    engine.parseRule("stmt", "hit", [](qilarium::parser::ParserContext &context) {
        context.consume("hit");
        return qilarium::ast::Node::make("HitStmt");
    });
    engine.statement("HitStmt", [&hits](const qilarium::ast::Node &, qilarium::runtime::RuntimeContext &) {
        ++hits;
    });

    const auto program{engine.parse("{ stop hit }")};
    CHECK(throwsRuntimeError([&]() { (void)engine.eval(*program); }));
    CHECK_EQ(hits, 0);
}
