/**
 * @file runtime_tests.cpp
 * @brief Frontière d’exécution, isolation des appels et propagation des erreurs.
 */
#include "qilarium/engine/execution/Runtime.hpp"
#include "support/Runtime.hpp"

#include <stdexcept>
#include <string>
#include <type_traits>

namespace {

using qilarium::ast::Node;
using qilarium::runtime::Runtime;
using qilarium::runtime::RuntimeContext;
using qilarium::runtime::RuntimeRegistry;
using qilarium::runtime::Value;
using qilarium::runtime::test::throwsRuntimeError;

} // namespace

/// @brief Refuse un signal non traité à la sortie d’une instruction racine.
TEST(Runtime, RejectsUnhandledControlSignalsAtRootBoundary) {
    RuntimeRegistry registry{};
    registry.statement("Signal", [](const Node &, RuntimeContext &context) {
        context.signal({qilarium::ids::ControlSignalKind{"test.stop"}, Value::voidValue()});
    });

    Runtime runtime{registry};
    Node root{"Signal"};

    CHECK(throwsRuntimeError([&] { runtime.exec(root); },
                             "Runtime::exec: unhandled control signal 'test.stop'"));
}

/// @brief Évalue une expression racine dans un environnement initialement vide.
TEST(Runtime, EvalCreatesContextAndEvaluatesRoot) {
    RuntimeRegistry registry{};

    registry.expression("Literal", [](const Node &, RuntimeContext &context) {
        CHECK(context.env().resolve("temporary") == nullptr);
        context.env().define("temporary", Value::integer(1));
        return Value::integer(42);
    });

    Runtime runtime{registry};
    Node root{"Literal"};

    CHECK(runtime.eval(root).asInt() == 42);
}

/// @brief Exécute le gestionnaire de l’instruction racine.
TEST(Runtime, ExecCreatesContextAndExecutesRoot) {
    RuntimeRegistry registry{};
    bool called{false};

    registry.statement("Stmt", [&](const Node &, RuntimeContext &context) {
        called = true;
        context.env().define("x", Value::integer(1));
    });

    Runtime runtime{registry};
    Node root{"Stmt"};

    runtime.exec(root);

    CHECK(called);
}

/// @brief Isole les variables de deux évaluations avec le même registre.
TEST(Runtime, EvalUsesFreshContextEachCall) {
    RuntimeRegistry registry{};
    int calls{0};

    registry.expression("Counter", [&](const Node &, RuntimeContext &context) {
        ++calls;
        CHECK(context.env().resolve("x") == nullptr);
        context.env().define("x", Value::integer(calls));
        return Value::integer(calls);
    });

    Runtime runtime{registry};
    Node root{"Counter"};

    CHECK(runtime.eval(root).asInt() == 1);
    CHECK(runtime.eval(root).asInt() == 2);
}

/// @brief Un lanceur ne peut emprunter un registre temporaire.
static_assert(!std::is_constructible_v<Runtime, RuntimeRegistry &&>);

/// @brief Une expression racine doit consommer son signal avant de livrer son résultat à l’hôte.
TEST(Runtime, EvalRejectsUnhandledReturn) {
    RuntimeRegistry registry;
    registry.expression("Escape", [](const Node &, RuntimeContext &ctx) {
        ctx.returnValue(Value::integer(77));
        return Value::integer(42);
    });
    Runtime runtime{registry};
    CHECK(throwsRuntimeError([&] { runtime.eval(Node{"Escape"}); },
                             "Runtime::eval: unhandled control signal 'return'"));
}

/// @brief Les exceptions d’un gestionnaire se propagent sans laisser de contexte à l’appel suivant.
TEST(Runtime, FreshContextAfterFailedExecution) {
    RuntimeRegistry registry;
    int calls = 0;
    registry.statement("Run", [&](const Node &, RuntimeContext &ctx) {
        CHECK(!ctx.hasBoundNode("f"));
        CHECK(!ctx.hasSignal());
        CHECK(ctx.env().resolve("x") == nullptr);
        ctx.bindNode("f", Node::make("F"));
        ctx.env().define("x", Value::integer(1));
        if (++calls == 1) {
            ctx.pushScope();
            ctx.returnValue(Value::integer(2));
            throw std::runtime_error("handler failed");
        }
    });
    const Runtime runtime{registry};
    const Node node{"Run"};
    CHECK(throwsRuntimeError([&] { runtime.exec(node); }, "handler failed"));
    runtime.exec(node);
    runtime.exec(node);
    CHECK_EQ(calls, 3);
}

/// @brief Deux contextes persistants partagent les mêmes fonctions et isolent leurs états.
TEST(Runtime, PersistentContextsRemainIndependent) {
    RuntimeRegistry registry;
    registry.statement("Write", [](const Node &node, RuntimeContext &ctx) {
        ctx.env().define("x", Value::integer(node.integer("value")));
    });
    registry.expression("Read", [](const Node &, RuntimeContext &ctx) {
        const auto *value = ctx.env().resolve("x");
        return value ? *value : Value::voidValue();
    });
    RuntimeContext first{registry};
    RuntimeContext second{registry};
    Node write{"Write"};
    first.exec(write.set("value", 20));
    second.exec(write.set("value", 22));
    const Node read{"Read"};
    CHECK_EQ(first.eval(read).asInt(), 20);
    CHECK_EQ(second.eval(read).asInt(), 22);
    CHECK_EQ(Runtime{registry}.eval(read).toString(), "void");
}
