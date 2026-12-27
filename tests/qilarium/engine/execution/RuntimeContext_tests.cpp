/**
 * @file runtime_context_tests.cpp
 * @brief Portées, identité du registre et liaisons de déclarations.
 */
#include "qilarium/engine/execution/RuntimeContext.hpp"
#include "support/Runtime.hpp"

#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

using qilarium::ast::Node;
using qilarium::ast::NodePtr;
using qilarium::runtime::RuntimeContext;
using qilarium::runtime::RuntimeRegistry;
using qilarium::runtime::Value;
using qilarium::runtime::test::throwsRuntimeError;

} // namespace

/// @brief Vérifie la vacuité de la portée initiale.
TEST(RuntimeContext, StartsWithRootEnvironment) {
    RuntimeRegistry registry{};
    RuntimeContext context{registry};

    CHECK(context.env().resolve("x") == nullptr);
}

/// @brief Relie la portée créée à la précédente.
TEST(RuntimeContext, PushScopeCreatesNestedEnvironment) {
    RuntimeRegistry registry{};
    RuntimeContext context{registry};

    context.env().define("x", Value::integer(1));
    context.pushScope();

    CHECK(context.env().resolve("x") != nullptr);
    CHECK(context.env().resolve("x")->asInt() == 1);

    context.env().define("y", Value::integer(2));
    CHECK(context.env().resolve("y")->asInt() == 2);
}

/// @brief Supprime les variables locales et conserve celles du parent.
TEST(RuntimeContext, PopScopeRestoresParentEnvironment) {
    RuntimeRegistry registry{};
    RuntimeContext context{registry};

    context.env().define("x", Value::integer(1));
    context.pushScope();
    context.env().define("y", Value::integer(2));

    CHECK(context.env().resolve("y") != nullptr);

    context.popScope();

    CHECK(context.env().resolve("x") != nullptr);
    CHECK(context.env().resolve("y") == nullptr);
}

/// @brief Protège la portée racine contre un dépilement.
TEST(RuntimeContext, RejectsPoppingRootScope) {
    RuntimeRegistry registry{};
    RuntimeContext context{registry};

    CHECK(throwsRuntimeError([&] { context.popScope(); }));
}

/// @brief Vérifie l’identité du registre emprunté.
TEST(RuntimeContext, ReturnsAssociatedRegistry) {
    RuntimeRegistry registry{};
    RuntimeContext context{registry};

    CHECK(&context.registry() == &registry);
}

/// @brief Retrouve le nœud partagé et traite un nom de liaison inconnu.
TEST(RuntimeContext, BindsAndFindsNodes) {
    RuntimeRegistry registry{};
    RuntimeContext context{registry};

    NodePtr bound{Node::make("Function")};

    context.bindNode("foo", bound);

    CHECK(context.hasBoundNode("foo"));
    CHECK(context.boundNode("foo") == bound);
    CHECK(context.boundNode("bar") == nullptr);
}

/// @brief Fait pointer un nom existant vers la nouvelle déclaration.
TEST(RuntimeContext, ReplacesExistingNodeBinding) {
    RuntimeRegistry registry{};
    RuntimeContext context{registry};

    NodePtr first{Node::make("First")};
    NodePtr second{Node::make("Second")};

    context.bindNode("x", first);
    context.bindNode("x", second);

    CHECK(context.boundNode("x") == second);
}

/// @brief Refuse les noms vides et les nœuds nuls.
TEST(RuntimeContext, RejectsInvalidNodeBindings) {
    RuntimeRegistry registry{};
    RuntimeContext context{registry};

    CHECK(throwsRuntimeError([&] { context.bindNode("", Node::make("Node")); }));
    CHECK(throwsRuntimeError([&] { context.bindNode("x", nullptr); }));
}

/// @brief Transmet une expression au registre associé.
TEST(RuntimeContext, EvalDelegatesToRegistry) {
    RuntimeRegistry registry{};
    registry.expression("Literal", [](const Node &, RuntimeContext &) { return Value::integer(7); });

    RuntimeContext context{registry};
    Node root{"Literal"};

    CHECK(context.eval(root).asInt() == 7);
}

/// @brief Transmet une instruction au registre associé.
TEST(RuntimeContext, ExecDelegatesToRegistry) {
    RuntimeRegistry registry{};
    bool called{false};

    registry.statement("Stmt", [&](const Node &, RuntimeContext &) { called = true; });

    RuntimeContext context{registry};
    Node root{"Stmt"};

    context.exec(root);

    CHECK(called);
}

/// @brief Le registre est emprunté et chaque contexte est l’unique propriétaire de ses portées.
static_assert(!std::is_constructible_v<RuntimeContext, RuntimeRegistry &&>);
static_assert(!std::is_copy_constructible_v<RuntimeContext>);
static_assert(std::is_move_constructible_v<RuntimeContext>);

/// @brief Un premier accès en lecture seule et les accès suivants désignent la même racine.
TEST(RuntimeContext, ConstFirstAccessKeepsRootIdentity) {
    RuntimeRegistry registry;
    RuntimeContext context{registry};
    const auto &view = std::as_const(context);
    const auto *root = &view.env();
    CHECK(root->resolve("x") == nullptr);
    CHECK(context.env().define("x", Value::integer(9)));
    CHECK(root == &context.env());
    CHECK_EQ(root->resolve("x")->asInt(), 9);
    context.pushScope();
    CHECK(&view.env() != root);
    CHECK(view.env().resolve("x") == root->resolve("x"));
    context.popScope();
    CHECK(&view.env() == root);
    CHECK(throwsRuntimeError([&] { context.popScope(); }));
}

/// @brief Les liens parents restent valides après croissance et déplacement de toute la pile.
TEST(RuntimeContext, MovePreservesLiveScopes) {
    RuntimeRegistry registry;
    RuntimeContext original{registry};
    std::vector<const qilarium::runtime::Environment *> addresses{&original.env()};
    original.env().define("origin", Value::integer(42));
    for (int i = 0; i < 2048; ++i) {
        original.pushScope();
        original.env().define("index", Value::integer(i));
        addresses.push_back(&original.env());
    }
    original.bindNode("function", Node::make("Function"));
    original.returnValue(Value::integer(13));
    RuntimeContext moved{std::move(original)};
    CHECK(&moved.registry() == &registry);
    CHECK_EQ(moved.takeReturn().asInt(), 13);
    CHECK(moved.hasBoundNode("function"));
    CHECK(moved.env().resolve("origin") == addresses.front()->resolve("origin"));
    while (addresses.size() > 1) {
        CHECK(&moved.env() == addresses.back());
        REQUIRE(moved.env().resolve("index") != nullptr);
        CHECK_EQ(moved.env().resolve("index")->asInt(), static_cast<int>(addresses.size()) - 2);
        addresses.pop_back();
        moved.popScope();
    }
    CHECK(&moved.env() == addresses.front());
    CHECK(moved.env().resolve("index") == nullptr);
}

/// @brief Les itérations successives libèrent toutes les variables de la portée quittée.
TEST(RuntimeContext, ReusedScopeStartsEmpty) {
    RuntimeRegistry registry;
    RuntimeContext context{registry};
    for (int i = 0; i < 128; ++i) {
        context.pushScope();
        CHECK(context.env().resolve("iteration") == nullptr);
        CHECK(context.env().define("iteration", Value::integer(i)));
        context.popScope();
    }
    CHECK(context.env().resolve("iteration") == nullptr);
}

/// @brief Les déclarations survivent au dépilement et libèrent leur nœud lors du remplacement.
TEST(RuntimeContext, NodeBindingLifetimeIsIndependentOfScopes) {
    RuntimeRegistry registry;
    RuntimeContext context{registry};
    std::weak_ptr<Node> observer;
    {
        context.pushScope();
        auto function = Node::make("Function");
        observer = function;
        context.bindNode("f", std::move(function));
        context.popScope();
    }
    CHECK(!observer.expired());
    CHECK(throwsRuntimeError([&] { context.bindNode("f", nullptr); }));
    CHECK(context.boundNode("f") == observer.lock());
    context.bindNode("f", Node::make("Replacement"));
    CHECK(observer.expired());
    CHECK_EQ(context.boundNode("f")->kind(), "Replacement");
}
