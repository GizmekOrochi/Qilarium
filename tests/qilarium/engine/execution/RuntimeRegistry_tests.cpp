/**
 * @file runtime_registry_tests.cpp
 * @brief Enregistrement et appel des gestionnaires de l’AST.
 */
#include "qilarium/engine/execution/RuntimeContext.hpp"
#include "support/Runtime.hpp"

#include <stdexcept>
#include <string>

namespace {

using qilarium::ast::Node;
using qilarium::ast::NodePtr;
using qilarium::registry::DuplicatePolicy;
using qilarium::registry::RegisterStatus;
using qilarium::runtime::RuntimeContext;
using qilarium::runtime::RuntimeRegistry;
using qilarium::runtime::Value;
using qilarium::runtime::test::throwsRuntimeError;

} // namespace

/// @brief Enregistre puis appelle un évaluateur par nom de catégorie.
TEST(RuntimeRegistry, RegistersAndEvaluatesExpression) {
    RuntimeRegistry registry{};

    CHECK(registry.expression("Literal", [](const Node &, RuntimeContext &) {
        return Value::integer(42);
    }) == RegisterStatus::Inserted);

    RuntimeContext context{registry};
    Node node{"Literal"};

    CHECK(registry.eval(node, context).asInt() == 42);
}

/// @brief Vérifie que la clé typée et le nom du nœud désignent le même évaluateur.
TEST(RuntimeRegistry, RegistersExpressionWithTypedKind) {
    RuntimeRegistry registry{};
    qilarium::ids::NodeKind kind{"Literal"};

    CHECK(registry.expression(kind, [](const Node &, RuntimeContext &) {
        return Value::integer(10);
    }) == RegisterStatus::Inserted);

    RuntimeContext context{registry};
    Node node{"Literal"};

    CHECK(registry.eval(node, context).asInt() == 10);
}

/// @brief Refuse une catégorie ou un évaluateur vide.
TEST(RuntimeRegistry, RejectsInvalidExpressionRegistration) {
    RuntimeRegistry registry{};

    CHECK(throwsRuntimeError([&] {
        registry.expression("", [](const Node &, RuntimeContext &) { return Value::voidValue(); });
    }));
    CHECK(throwsRuntimeError([&] { registry.expression("Literal", {}); }));
}

/// @brief Signale une expression inconnue lors de son évaluation.
TEST(RuntimeRegistry, RejectsMissingExpressionHandler) {
    RuntimeRegistry registry{};
    RuntimeContext context{registry};
    Node node{"Missing"};

    CHECK(throwsRuntimeError([&] {
        static_cast<void>(registry.eval(node, context));
    }));
}

/// @brief Enregistre et appelle un gestionnaire d’instruction nommé.
TEST(RuntimeRegistry, RegistersAndExecutesStatement) {
    RuntimeRegistry registry{};
    bool called{false};

    CHECK(registry.statement("Stmt", [&](const Node &, RuntimeContext &) {
        called = true;
    }) == RegisterStatus::Inserted);

    RuntimeContext context{registry};
    Node node{"Stmt"};

    registry.exec(node, context);

    CHECK(called);
}

/// @brief Vérifie l’enregistrement d’une instruction par identifiant typé.
TEST(RuntimeRegistry, RegistersStatementWithTypedKind) {
    RuntimeRegistry registry{};
    bool called{false};
    qilarium::ids::NodeKind kind{"Stmt"};

    CHECK(registry.statement(kind, [&](const Node &, RuntimeContext &) {
        called = true;
    }) == RegisterStatus::Inserted);

    RuntimeContext context{registry};
    Node node{"Stmt"};

    registry.exec(node, context);

    CHECK(called);
}

/// @brief Refuse une instruction sans nom ou sans comportement.
TEST(RuntimeRegistry, RejectsInvalidStatementRegistration) {
    RuntimeRegistry registry{};

    CHECK(throwsRuntimeError([&] { registry.statement("", [](const Node &, RuntimeContext &) {}); }));
    CHECK(throwsRuntimeError([&] { registry.statement("Stmt", {}); }));
}

/// @brief Signale une instruction dépourvue de gestionnaire.
TEST(RuntimeRegistry, RejectsMissingStatementHandler) {
    RuntimeRegistry registry{};
    RuntimeContext context{registry};
    Node node{"Missing"};

    CHECK(throwsRuntimeError([&] { registry.exec(node, context); }));
}

/// @brief Transmet le pointeur du nœud au gestionnaire de déclaration.
TEST(RuntimeRegistry, RegistersAndExecutesDeclaration) {
    RuntimeRegistry registry{};
    bool called{false};

    CHECK(registry.declaration("Decl", [&](const NodePtr &node, RuntimeContext &) {
        called = node != nullptr && node->kind() == "Decl";
    }) == RegisterStatus::Inserted);

    RuntimeContext context{registry};
    NodePtr node{Node::make("Decl")};

    registry.declare(node, context);

    CHECK(called);
}

/// @brief Vérifie l’enregistrement d’une déclaration par identifiant typé.
TEST(RuntimeRegistry, RegistersDeclarationWithTypedKind) {
    RuntimeRegistry registry{};
    bool called{false};
    qilarium::ids::NodeKind kind{"Decl"};

    CHECK(registry.declaration(kind, [&](const NodePtr &, RuntimeContext &) {
        called = true;
    }) == RegisterStatus::Inserted);

    RuntimeContext context{registry};
    NodePtr node{Node::make("Decl")};

    registry.declare(node, context);

    CHECK(called);
}

/// @brief Confirme le traitement d’une déclaration reconnue.
TEST(RuntimeRegistry, TryDeclareReturnsTrueWhenHandled) {
    RuntimeRegistry registry{};

    registry.declaration("Decl", [](const NodePtr &, RuntimeContext &) {});

    RuntimeContext context{registry};
    NodePtr node{Node::make("Decl")};

    CHECK(registry.tryDeclare(node, context));
}

/// @brief Ignore une déclaration absente ou inconnue en mode facultatif.
TEST(RuntimeRegistry, TryDeclareReturnsFalseForNullOrMissingNode) {
    RuntimeRegistry registry{};
    RuntimeContext context{registry};

    CHECK(!registry.tryDeclare(nullptr, context));

    NodePtr node{Node::make("Missing")};
    CHECK(!registry.tryDeclare(node, context));
}

/// @brief Refuse une déclaration sans nom ou sans gestionnaire.
TEST(RuntimeRegistry, RejectsInvalidDeclarationRegistration) {
    RuntimeRegistry registry{};

    CHECK(throwsRuntimeError([&] {
        registry.declaration("", [](const NodePtr &, RuntimeContext &) {});
    }));

    CHECK(throwsRuntimeError([&] {
        registry.declaration("Decl", {});
    }));
}

/// @brief Exige un nœud et un gestionnaire en mode strict.
TEST(RuntimeRegistry, RejectsInvalidDeclarationExecution) {
    RuntimeRegistry registry{};
    RuntimeContext context{registry};

    CHECK(throwsRuntimeError([&] { registry.declare(nullptr, context); },
                             "RuntimeRegistry::declare: node cannot be null"));

    NodePtr node{Node::make("Missing")};

    CHECK(throwsRuntimeError([&] { registry.declare(node, context); },
                             "RuntimeRegistry::declare: no runtime declaration handler for 'Missing'"));
}

/// @brief Applique la stratégie Ignore aux doublons d’expressions.
TEST(RuntimeRegistry, DuplicateExpressionUsesPolicy) {
    RuntimeRegistry registry{DuplicatePolicy::Ignore};

    CHECK(registry.expression("Literal", [](const Node &, RuntimeContext &) {
        return Value::integer(1);
    }) == RegisterStatus::Inserted);

    CHECK(registry.expression("Literal", [](const Node &, RuntimeContext &) {
        return Value::integer(2);
    }) == RegisterStatus::Ignored);
}

/// @brief Le même identifiant sélectionne trois comportements indépendants dans un contexte partagé.
TEST(RuntimeRegistry, IndependentTablesShareOneContext) {
    RuntimeRegistry registry;
    registry.declaration("Item", [](const NodePtr &node, RuntimeContext &ctx) {
        ctx.bindNode("item", node);
    });
    registry.statement("Item", [](const Node &node, RuntimeContext &ctx) {
        CHECK(ctx.boundNode("item").get() == &node);
        CHECK(ctx.env().define("value", Value::integer(42)));
    });
    registry.expression("Item", [](const Node &, RuntimeContext &ctx) {
        const auto *slot = ctx.env().resolve("value");
        REQUIRE(slot != nullptr);
        return *slot;
    });
    RuntimeContext context{registry};
    const auto node = Node::make("Item");
    registry.declare(node, context);
    context.exec(*node);
    CHECK_EQ(context.eval(*node).asInt(), 42);
}

/// @brief La stratégie Error conserve le gestionnaire initial même après plusieurs appels.
TEST(RuntimeRegistry, DuplicateErrorPreservesStatefulHandler) {
    RuntimeRegistry registry;
    registry.expression("Count", [n = 0](const Node &, RuntimeContext &) mutable {
        return Value::integer(++n);
    });
    RuntimeContext context{registry};
    const Node counter{"Count"};
    CHECK_EQ(context.eval(counter).asInt(), 1);
    CHECK(throwsRuntimeError([&] {
        registry.expression("Count", [](const Node &, RuntimeContext &) { return Value::integer(-1); });
    }, "RuntimeRegistry::expression: duplicate registration 'Count'"));
    CHECK_EQ(context.eval(counter).asInt(), 2);
}

/// @brief Le remplacement par identifiant typé est visible depuis un contexte déjà créé.
TEST(RuntimeRegistry, ReplacementUpdatesAllHandlerTables) {
    RuntimeRegistry registry{DuplicatePolicy::Replace};
    RuntimeContext context{registry};
    const qilarium::ids::NodeKind id{"Item"};
    const auto item = Node::make(id);
    int seen = 0;
    for (int i : {1, 2}) {
        const auto status = i == 1 ? RegisterStatus::Inserted : RegisterStatus::Replaced;
        CHECK(registry.expression(id, [i](const Node &, RuntimeContext &) {
            return Value::integer(i);
        }) == status);
        CHECK(registry.declaration(id, [i, &seen](const NodePtr &, RuntimeContext &) { seen = 10 * i; }) == status);
        CHECK(registry.statement(id, [i, &seen](const Node &, RuntimeContext &) { seen = i; }) == status);
        CHECK_EQ(context.eval(*item).asInt(), i);
        registry.declare(item, context);
        CHECK_EQ(seen, 10 * i);
        context.exec(*item);
        CHECK_EQ(seen, i);
    }
}

/// @brief Un échec du gestionnaire ne doit jamais être confondu avec une déclaration inconnue.
TEST(RuntimeRegistry, TryDeclarePropagatesHandlerErrors) {
    RuntimeRegistry registry;
    RuntimeContext context{registry};
    int calls = 0;
    registry.declaration("Decl", [&](const NodePtr &, RuntimeContext &) {
        ++calls;
        throw std::runtime_error("invalid declaration");
    });
    const auto node = Node::make("Decl");
    CHECK(throwsRuntimeError([&] { registry.tryDeclare(node, context); }, "invalid declaration"));
    CHECK(throwsRuntimeError([&] { registry.declare(node, context); }, "invalid declaration"));
    CHECK_EQ(calls, 2);
}
