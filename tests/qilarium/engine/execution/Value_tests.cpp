/**
 * @file runtime_value_tests.cpp
 * @brief Valeurs, conversions et formatage des collections.
 */
#include "qilarium/engine/execution/Value.hpp"
#include "support/Runtime.hpp"

#include <limits>
#include <string>
#include <utility>

namespace {

using qilarium::runtime::Array;
using qilarium::runtime::Object;
using qilarium::runtime::Value;
using qilarium::runtime::test::throwsRuntimeError;

} // namespace

/// @brief Vérifie que la construction par défaut fournit une valeur vide et fausse.
TEST(Value, DefaultConstructionCreatesVoid) {
    Value value{};

    CHECK(!value.truthy());
    CHECK(value.toString() == "void");
}

/// @brief Vérifie la représentation de la valeur sans résultat.
TEST(Value, VoidValueCreatesVoid) {
    Value value{Value::voidValue()};

    CHECK(!value.truthy());
    CHECK(value.toString() == "void");
}

/// @brief Contrôle la lecture exacte d’un entier et sa promotion en double.
TEST(Value, CreatesIntegerValue) {
    Value value{Value::integer(42)};

    CHECK(value.asInt() == 42);
    CHECK(value.asFloat() == 42.0);
    CHECK(value.truthy());
    CHECK(value.toString() == "42");
}

/// @brief Vérifie la lecture et les six décimales du format flottant.
TEST(Value, CreatesFloatingValue) {
    Value value{Value::floating(3.5)};

    CHECK(value.asFloat() == 3.5);
    CHECK(value.truthy());
    CHECK(value.toString().find("3.500000") != std::string::npos);
}

/// @brief Distingue les deux valeurs logiques et leurs textes.
TEST(Value, CreatesBooleanValue) {
    Value trueValue{Value::boolean(true)};
    Value falseValue{Value::boolean(false)};

    CHECK(trueValue.asBool());
    CHECK(!falseValue.asBool());
    CHECK(trueValue.truthy());
    CHECK(!falseValue.truthy());
    CHECK(trueValue.toString() == "true");
    CHECK(falseValue.toString() == "false");
}

/// @brief Conserve les caractères d’une chaîne non vide.
TEST(Value, CreatesStringValue) {
    Value value{Value::string("hello")};

    CHECK(value.truthy());
    CHECK(value.toString() == "hello");
}

/// @brief Couvre les règles de vérité des scalaires et du texte.
TEST(Value, TruthinessRules) {
    CHECK(!Value::voidValue().truthy());

    CHECK(!Value::integer(0).truthy());
    CHECK(Value::integer(1).truthy());
    CHECK(Value::integer(-1).truthy());

    CHECK(!Value::floating(0.0).truthy());
    CHECK(Value::floating(0.5).truthy());

    CHECK(!Value::boolean(false).truthy());
    CHECK(Value::boolean(true).truthy());

    CHECK(!Value::string("").truthy());
    CHECK(Value::string("x").truthy());
}

/// @brief Refuse les alternatives ne contenant pas un entier.
TEST(Value, RejectsInvalidAsInt) {
    CHECK(throwsRuntimeError([] { static_cast<void>(Value::floating(1.5).asInt()); }));
    CHECK(throwsRuntimeError([] { static_cast<void>(Value::boolean(true).asInt()); }));
    CHECK(throwsRuntimeError([] { static_cast<void>(Value::string("1").asInt()); }));
    CHECK(throwsRuntimeError([] { static_cast<void>(Value::voidValue().asInt()); }));
}

/// @brief Refuse la promotion des alternatives non numériques.
TEST(Value, RejectsInvalidAsFloat) {
    CHECK(throwsRuntimeError([] { static_cast<void>(Value::boolean(true).asFloat()); }));
    CHECK(throwsRuntimeError([] { static_cast<void>(Value::string("1").asFloat()); }));
    CHECK(throwsRuntimeError([] { static_cast<void>(Value::voidValue().asFloat()); }));
}

/// @brief Distingue l’extraction stricte d’un booléen du test de vérité.
TEST(Value, RejectsInvalidAsBool) {
    CHECK(throwsRuntimeError([] { static_cast<void>(Value::integer(1).asBool()); }));
    CHECK(throwsRuntimeError([] { static_cast<void>(Value::string("true").asBool()); }));
    CHECK(throwsRuntimeError([] { static_cast<void>(Value::voidValue().asBool()); }));
}

/// @brief Respecte l’ordre et les séparateurs d’un tableau hétérogène.
TEST(Value, ArrayToString) {
    Array array{};
    array.push_back(Value::integer(1));
    array.push_back(Value::string("two"));
    array.push_back(Value::boolean(true));

    Value value{Value::Data{array}};

    CHECK(value.truthy());
    CHECK(value.toString() == "[1, two, true]");
}

/// @brief Vérifie qu’un tableau vide reste vrai et affiche deux crochets.
TEST(Value, EmptyArrayToString) {
    Value value{Value::Data{Array{}}};

    CHECK(value.truthy());
    CHECK(value.toString() == "[]");
}

/// @brief Vérifie le contenu d’un objet indépendamment de l’ordre des clés.
TEST(Value, ObjectToStringContainsEntries) {
    Object object{};
    object.emplace("a", Value::integer(1));
    object.emplace("b", Value::string("two"));

    Value value{Value::Data{object}};
    const std::string text{value.toString()};

    CHECK(value.truthy());
    CHECK(text.front() == '{');
    CHECK(text.back() == '}');
    CHECK(text.find("a: 1") != std::string::npos);
    CHECK(text.find("b: two") != std::string::npos);
}

/// @brief Vérifie la capacité du tampon entier pour les valeurs extrêmes, signe compris.
TEST(Value, FormatsIntegerLimits) {
    for (const int n : {std::numeric_limits<int>::min(), -1, 0, std::numeric_limits<int>::max()}) {
        const auto value = Value::integer(n);
        CHECK_EQ(value.toString(), std::to_string(n));
        CHECK_EQ(value.asInt(), n);
        CHECK_EQ(value.asFloat(), static_cast<double>(n));
    }
}

/// @brief Préserve la règle de vérité et le format du zéro signé et des valeurs non finies.
TEST(Value, FloatingPointEdges) {
    const auto zero = Value::floating(-0.0);
    CHECK(!zero.truthy());
    CHECK_EQ(zero.toString(), std::to_string(-0.0));
    if constexpr (std::numeric_limits<double>::has_quiet_NaN) {
        CHECK(Value::floating(std::numeric_limits<double>::quiet_NaN()).truthy());
    }
    if constexpr (std::numeric_limits<double>::has_infinity) {
        CHECK(Value::floating(std::numeric_limits<double>::infinity()).truthy());
    }
}

/// @brief Vérifie les séparateurs, les chaînes binaires et le rendu des collections vides.
TEST(Value, NestedCollectionsPreserveEveryByte) {
    const std::string text{"a\0b", 3};
    Array items{Value::voidValue(), Value::boolean(false), Value::string(text), Value::floating(0.5)};
    Object record;
    record.emplace("items", Value{Value::Data{std::move(items)}});
    const Value value{Value::Data{std::move(record)}};
    CHECK_EQ(value.toString(), "{items: [void, false, " + text + ", " + std::to_string(0.5) + "]}");
    const Value empty{Value::Data{Object{}}};
    CHECK(empty.truthy());
    CHECK_EQ(empty.toString(), "{}");
}

/// @brief Exerce la croissance du tampon d’affichage avec une chaîne profonde et plusieurs réallocations.
TEST(Value, DeepTextUsesBalancedDelimiters) {
    constexpr int depth = 64;
    const std::string text(4096, 'z');
    Value value = Value::string(text);
    for (int i = 0; i < depth; ++i) {
        Array parent;
        parent.emplace_back(std::move(value));
        value = Value{Value::Data{std::move(parent)}};
    }
    const std::string expected = std::string(depth, '[') + text + std::string(depth, ']');
    CHECK_EQ(value.toString(), expected);
    CHECK_EQ(value.toString(), expected);
}
