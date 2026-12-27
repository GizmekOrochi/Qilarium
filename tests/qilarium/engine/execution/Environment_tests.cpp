/**
 * @file runtime_environment_tests.cpp
 * @brief Déclaration, recherche et modification de variables locales ou héritées.
 */
#include "qilarium/engine/execution/Environment.hpp"
#include "support/Runtime.hpp"

#include <deque>
#include <string>
#include <utility>

namespace {

using qilarium::runtime::Environment;
using qilarium::runtime::Value;
using qilarium::runtime::test::throwsRuntimeError;

} // namespace

/// @brief Retrouve la valeur d’une déclaration locale.
TEST(Environment, DefinesAndResolvesValue) {
    Environment env{};

    CHECK(env.define("x", Value::integer(42)));

    Value *value{env.resolve("x")};

    CHECK(value != nullptr);
    CHECK(value->asInt() == 42);
}

/// @brief Refuse une déclaration anonyme.
TEST(Environment, RejectsEmptyDefinitionName) {
    Environment env{};

    CHECK(throwsRuntimeError([&] { env.define("", Value::integer(1)); }));
}

/// @brief Conserve la valeur initiale après une déclaration en double.
TEST(Environment, DoesNotRedefineExistingLocalBinding) {
    Environment env{};

    CHECK(env.define("x", Value::integer(1)));
    CHECK(!env.define("x", Value::integer(2)));

    Value *value{env.resolve("x")};
    CHECK(value != nullptr);
    CHECK(value->asInt() == 1);
}

/// @brief Signale l’absence d’une variable sans l’insérer.
TEST(Environment, ReturnsNullForMissingBinding) {
    Environment env{};

    CHECK(env.resolve("missing") == nullptr);
}

/// @brief Modifie la variable de la portée courante.
TEST(Environment, AssignsExistingLocalBinding) {
    Environment env{};
    env.define("x", Value::integer(1));

    CHECK(env.assign("x", Value::integer(99)));

    Value *value{env.resolve("x")};
    CHECK(value != nullptr);
    CHECK(value->asInt() == 99);
}

/// @brief Vérifie qu’une affectation inconnue ne déclare aucune variable.
TEST(Environment, DoesNotAssignMissingBinding) {
    Environment env{};

    CHECK(!env.assign("missing", Value::integer(99)));
    CHECK(env.resolve("missing") == nullptr);
}

/// @brief Retrouve la variable empruntée à une portée englobante.
TEST(Environment, ResolvesParentBinding) {
    Environment parent{};
    parent.define("x", Value::integer(10));

    Environment child{&parent};

    Value *value{child.resolve("x")};

    CHECK(value != nullptr);
    CHECK(value->asInt() == 10);
}

/// @brief Autorise le masquage d’un nom sans écraser sa valeur externe.
TEST(Environment, LocalBindingShadowsParent) {
    Environment parent{};
    parent.define("x", Value::integer(10));

    Environment child{&parent};
    child.define("x", Value::integer(20));

    CHECK(child.resolve("x")->asInt() == 20);
    CHECK(parent.resolve("x")->asInt() == 10);
}

/// @brief Propage une affectation vers le parent propriétaire.
TEST(Environment, AssignUpdatesParentBindingWhenNoLocalBindingExists) {
    Environment parent{};
    parent.define("x", Value::integer(10));

    Environment child{&parent};

    CHECK(child.assign("x", Value::integer(30)));
    CHECK(parent.resolve("x")->asInt() == 30);
    CHECK(child.resolve("x")->asInt() == 30);
}

/// @brief Résout une variable depuis un environnement en lecture seule.
TEST(Environment, ConstResolveFindsValues) {
    Environment env{};
    env.define("x", Value::integer(5));

    const Environment &constEnv{env};
    const Value *value{constEnv.resolve("x")};

    CHECK(value != nullptr);
    CHECK(value->asInt() == 5);
}

/// @brief Une affectation atteint le parent visible le plus proche, y compris après masquage.
TEST(Environment, AssignStopsAtNearestBinding) {
    Environment root;
    Environment parent{&root};
    Environment local{&parent};
    CHECK(root.define("x", Value::integer(1)));
    CHECK(parent.define("x", Value::integer(2)));
    CHECK(local.assign("x", Value::integer(3)));
    CHECK_EQ(local.resolve("x"), parent.resolve("x"));
    CHECK_EQ(std::as_const(local).resolve("x"), parent.resolve("x"));
    CHECK_EQ(parent.resolve("x")->asInt(), 3);
    CHECK_EQ(root.resolve("x")->asInt(), 1);
}

/// @brief Les nouvelles insertions, les doublons et les affectations préservent l’adresse de la case.
TEST(Environment, BindingSurvivesRehashAndAssignment) {
    Environment scope;
    CHECK(scope.define("key", Value::integer(7)));
    Value *const slot = scope.resolve("key");
    REQUIRE(slot != nullptr);
    for (int i = 0; i < 2048; ++i) {
        CHECK(scope.define(std::to_string(i), Value::integer(i)));
    }
    CHECK(!scope.define("key", Value::integer(8)));
    CHECK(scope.resolve("key") == slot);
    CHECK_EQ(slot->asInt(), 7);
    CHECK(scope.assign("key", Value::string("ok")));
    CHECK(scope.resolve("key") == slot);
    CHECK_EQ(slot->toString(), "ok");
}

/// @brief Exerce la recherche réussie et infructueuse à grande profondeur dans les deux modes d’accès.
TEST(Environment, DeepParentChain) {
    std::deque<Environment> chain;
    chain.emplace_back().define("root", Value::integer(1));
    for (int i = 0; i < 16384; ++i) {
        chain.emplace_back(&chain.back());
    }
    auto &leaf = chain.back();
    CHECK(leaf.assign("root", Value::integer(42)));
    CHECK_EQ(std::as_const(leaf).resolve("root"), chain.front().resolve("root"));
    CHECK_EQ(chain.front().resolve("root")->asInt(), 42);
    CHECK(leaf.resolve("unknown") == nullptr);
    CHECK(std::as_const(leaf).resolve("unknown") == nullptr);
}
