/**
 * @file runtime_binary_tests.cpp
 * @brief Routage des opérateurs binaires et conflits de catégories.
 */
#include "qilarium/engine/execution/RuntimeContext.hpp"
#include "support/Runtime.hpp"

#include <string>
#include <utility>

namespace {

using qilarium::ast::Node;
using qilarium::ast::NodePtr;
using qilarium::registry::DuplicatePolicy;
using qilarium::registry::RegisterStatus;
using qilarium::runtime::RuntimeContext;
using qilarium::runtime::RuntimeRegistry;
using qilarium::runtime::Value;
using qilarium::runtime::test::throwsRuntimeError;

/**
 * @brief Construit une expression de la catégorie binaire par défaut.
 * @param op Identifiant placé dans le champ textuel de l’opération.
 * @return Nœud à soumettre au registre.
 */
Node binaryNode(std::string op) {
    Node node{"binary"};
    node.set("op", std::move(op));
    return node;
}

} // namespace

/// @brief Vérifie le nom initial de la catégorie binaire.
TEST(RuntimeRegistry, HasDefaultBinaryNodeKind) {
    RuntimeRegistry registry{};

    CHECK(registry.binaryNodeKind() == std::string{"binary"});
}

/// @brief Accepte un nom personnalisé avant l’installation des opérateurs.
TEST(RuntimeRegistry, SetsBinaryNodeKind) {
    RuntimeRegistry registry{};

    registry.setBinaryNodeKind("BinaryExpression");

    CHECK(registry.binaryNodeKind() == "BinaryExpression");
}

/// @brief Refuse une catégorie binaire anonyme.
TEST(RuntimeRegistry, RejectsEmptyBinaryNodeKind) {
    RuntimeRegistry registry{};

    CHECK(throwsRuntimeError([&] { registry.setBinaryNodeKind(""); }));
}

/// @brief Vérifie l’installation automatique du relais binaire.
TEST(RuntimeRegistry, RegistersBinaryOperatorAndEvaluatesThroughDispatcher) {
    RuntimeRegistry registry{};

    CHECK(registry.binaryOperator("+", [](const Node &, RuntimeContext &) {
        return Value::integer(3);
    }) == RegisterStatus::Inserted);

    RuntimeContext context{registry};
    Node node{binaryNode("+")};

    CHECK(registry.eval(node, context).asInt() == 3);
}

/// @brief Retrouve un opérateur enregistré avec un identifiant typé.
TEST(RuntimeRegistry, RegistersBinaryOperatorWithTypedOperation) {
    RuntimeRegistry registry{};
    qilarium::ids::Operation op{"+"};

    CHECK(registry.binaryOperator(op, [](const Node &, RuntimeContext &) {
        return Value::integer(5);
    }) == RegisterStatus::Inserted);

    RuntimeContext context{registry};
    Node node{binaryNode("+")};

    CHECK(registry.eval(node, context).asInt() == 5);
}

/// @brief Refuse un opérateur sans clé ou sans comportement.
TEST(RuntimeRegistry, RejectsInvalidBinaryOperatorRegistration) {
    RuntimeRegistry registry{};

    CHECK(throwsRuntimeError([&] {
        registry.binaryOperator("", [](const Node &, RuntimeContext &) { return Value::voidValue(); });
    }));

    CHECK(throwsRuntimeError([&] {
        registry.binaryOperator("+", {});
    }));
}

/// @brief Distingue un opérateur inconnu d’une catégorie binaire reconnue.
TEST(RuntimeRegistry, RejectsMissingBinaryOperatorHandler) {
    RuntimeRegistry registry{};
    registry.binaryOperator("+", [](const Node &, RuntimeContext &) {
        return Value::integer(1);
    });

    RuntimeContext context{registry};
    Node node{binaryNode("-")};

    CHECK(throwsRuntimeError([&] {
        static_cast<void>(registry.eval(node, context));
    }));
}

/// @brief Fige la catégorie du relais après sa première installation.
TEST(RuntimeRegistry, RejectsChangingBinaryNodeKindAfterDispatcherInstall) {
    RuntimeRegistry registry{};

    registry.binaryOperator("+", [](const Node &, RuntimeContext &) {
        return Value::integer(1);
    });

    CHECK(throwsRuntimeError([&] {
        registry.setBinaryNodeKind("OtherBinary");
    }));
}

/// @brief Une inscription invalide ne doit pas figer la catégorie du relais.
TEST(RuntimeRegistry, FailedRegistrationDoesNotFreezeKind) {
    RuntimeRegistry registry;
    CHECK(throwsRuntimeError([&] { registry.binaryOperator("bad", {}); }));
    registry.setBinaryNodeKind("Expr");
    registry.binaryOperator("id", [](const Node &, RuntimeContext &) { return Value::integer(9); });
    RuntimeContext context{registry};
    Node node{"Expr"};
    node.set("op", std::string{"id"});
    CHECK_EQ(context.eval(node).asInt(), 9);
    CHECK(throwsRuntimeError([&] { context.eval(binaryNode("id")); }));
}

/// @brief Un conflit strict laisse le gestionnaire en place et permet de corriger le nom du relais.
TEST(RuntimeRegistry, DispatcherConflictCanBeRetried) {
    RuntimeRegistry registry;
    registry.expression("binary", [](const Node &, RuntimeContext &) { return Value::integer(1); });
    const auto op = [](const Node &, RuntimeContext &) { return Value::integer(2); };
    CHECK(throwsRuntimeError([&] { registry.binaryOperator("id", op); },
                             "RuntimeRegistry::binaryOperator.dispatcher: duplicate registration 'binary'"));
    RuntimeContext context{registry};
    CHECK_EQ(context.eval(binaryNode("id")).asInt(), 1);
    CHECK(throwsRuntimeError([&] { registry.evalBinary(binaryNode("id"), context); }));
    registry.setBinaryNodeKind("Other");
    CHECK(registry.binaryOperator("id", op) == RegisterStatus::Inserted);
    CHECK_EQ(registry.evalBinary(binaryNode("id"), context).asInt(), 2);
}

/// @brief La stratégie Ignore protège le gestionnaire d’expression et le premier opérateur enregistrés.
TEST(RuntimeRegistry, IgnoredDispatcherPreservesOriginalExpression) {
    RuntimeRegistry registry{DuplicatePolicy::Ignore};
    const auto first = [](const Node &, RuntimeContext &) { return Value::integer(1); };
    const auto second = [](const Node &, RuntimeContext &) { return Value::integer(2); };
    registry.expression("binary", first);
    CHECK(registry.binaryOperator("op", second) == RegisterStatus::Inserted);
    CHECK(registry.binaryOperator("op", first) == RegisterStatus::Ignored);
    RuntimeContext context{registry};
    const Node node = binaryNode("op");
    CHECK_EQ(context.eval(node).asInt(), 1);
    CHECK_EQ(registry.evalBinary(node, context).asInt(), 2);
}

/// @brief Une copie du registre résout les opérations avec sa propre table après remplacement.
TEST(RuntimeRegistry, CopiedDispatcherUsesCurrentRegistry) {
    RuntimeRegistry registry{DuplicatePolicy::Replace};
    registry.expression("binary", [](const Node &, RuntimeContext &) { return Value::integer(0); });
    const std::string op(512, 'x');
    registry.binaryOperator(op, [](const Node &, RuntimeContext &) { return Value::integer(1); });
    RuntimeRegistry copy = registry;
    CHECK(copy.binaryOperator(op, [](const Node &, RuntimeContext &) {
        return Value::integer(2);
    }) == RegisterStatus::Replaced);
    RuntimeContext original{registry};
    RuntimeContext separate{copy};
    const Node node = binaryNode(op);
    CHECK_EQ(original.eval(node).asInt(), 1);
    CHECK_EQ(separate.eval(node).asInt(), 2);
}

/// @brief Le registre relit le champ op et rejette une clé absente, mal typée ou inconnue.
TEST(RuntimeRegistry, BinaryOperationTracksNodeChanges) {
    RuntimeRegistry registry;
    RuntimeContext context{registry};
    registry.binaryOperator("id", [](const Node &, RuntimeContext &) { return Value::integer(1); });
    Node node{"binary"};
    CHECK(throwsRuntimeError([&] { context.eval(node); }, "Node::field: invalid field name 'op'"));
    node.set("op", 2);
    CHECK(throwsRuntimeError([&] { context.eval(node); }, "Node::str: field 'op' is not a string"));
    node.set("op", std::string{"id"});
    CHECK_EQ(context.eval(node).asInt(), 1);
    node.set("op", std::string{"other"});
    CHECK(throwsRuntimeError([&] { context.eval(node); },
                             "RuntimeRegistry::evalBinary: no runtime binary operator handler for 'other'"));
}

/// @brief Le gestionnaire décide seul d’évaluer ou d’ignorer l’opérande droit.
TEST(RuntimeRegistry, BinaryHandlerOwnsShortCircuit) {
    RuntimeRegistry registry;
    int hits = 0;
    registry.expression("Flag", [](const Node &node, RuntimeContext &) {
        return Value::boolean(node.integer("value") != 0);
    });
    registry.expression("Count", [&](const Node &, RuntimeContext &) {
        ++hits;
        return Value::boolean(true);
    });
    registry.binaryOperator("and", [](const Node &node, RuntimeContext &ctx) {
        return Value::boolean(ctx.eval(*node.child("left")).asBool() && ctx.eval(*node.child("right")).asBool());
    });
    const NodePtr left = Node::make("Flag");
    Node expr = binaryNode("and");
    expr.set("left", left).set("right", Node::make("Count"));
    RuntimeContext context{registry};
    left->set("value", 0);
    CHECK(!context.eval(expr).asBool());
    CHECK_EQ(hits, 0);
    left->set("value", 1);
    CHECK(context.eval(expr).asBool());
    CHECK_EQ(hits, 1);
}
