#include "tester.hpp"

#include "qilarium/assets/atomic/AtomicController.hpp"
#include "qilarium/assets/essentials/EssentialsController.hpp"
#include "qilarium/assets/essentials/variables/Variables.hpp"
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
using qilarium::assets::essentials::variables::VariablesFeature;
using qilarium::controllers::EngineController;

TEST(VariablesFeature, InfoReturnsCorrectMetadata) {
    VariablesFeature feature{};
    EssentialInfo info{feature.info()};

    CHECK(info.id == "essentials.variables");
    CHECK(info.version == "0.1.0");
    CHECK(info.description == "Variable declarations, assignments, and lookups");
    CHECK(info.nodeKinds.size() == 3);
    CHECK(info.nodeKinds[0] == "VariableDeclaration");
    CHECK(info.nodeKinds[1] == "VariableExpression");
    CHECK(info.nodeKinds[2] == "AssignmentStatement");
}

TEST(VariablesFeature, PackContainsFeature) {
    auto pack{qilarium::assets::essentials::variables::variables()};

    CHECK(pack.features.size() == 1);
    CHECK(pack.features[0]->info().id == "essentials.variables");
}

TEST(VariablesFeature, StandardPackContainsVariableFeatures) {
    auto pack{qilarium::assets::essentials::variables::standard()};

    CHECK(pack.features.size() == 2);
    CHECK(pack.features[0]->info().id == "essentials.variables");
    CHECK(pack.features[1]->info().id == "essentials.variables.expression-statements");
}

TEST(VariablesFeature, DeclarationExecutes) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installProgram();
    essentials.installVariables();

    const auto program{engine.parse("let x = 42;")};
    engine.validate(*program);

    CHECK(engine.eval(*program).toString() == "void");
}

TEST(VariablesFeature, DeclarationAndLookupExecute) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    let x = 42;
    return x;
}
)")};

    engine.validate(*program);
    CHECK(engine.eval(*program).asInt() == 42);
}

TEST(VariablesFeature, AssignmentUpdatesExistingVariable) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    let x = 1;
    x = 42;
    return x;
}
)")};

    CHECK(engine.eval(*program).asInt() == 42);
}

TEST(VariablesFeature, AssignmentCreatesMissingVariable) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    x = 42;
    return x;
}
)")};

    CHECK(engine.eval(*program).asInt() == 42);
}

TEST(VariablesFeature, DuplicateDeclarationThrows) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    let x = 1;
    let x = 2;
    return x;
}
)")};

    CHECK(throwsRuntimeError([&]() { engine.eval(*program); }));
}

TEST(VariablesFeature, UnknownVariableThrows) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsController essentials{engine};
    essentials.installProgram();
    essentials.installVariables();
    essentials.installExpressionStatements();

    const auto program{engine.parse("unknown;")};

    CHECK(throwsRuntimeError([&]() { engine.eval(*program); }));
}

TEST(VariablesFeature, CustomSyntax) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsControllerOptions options{};
    options.variables.letKeyword = "var";
    options.variables.assignToken = ":=";

    qilarium::assets::essentials::EssentialsController essentials{engine, options};
    essentials.installProgram();
    essentials.installVariables();

    const auto program{engine.parse("var answer := 42;")};
    engine.validate(*program);
    CHECK(engine.eval(*program).toString() == "void");
}

TEST(VariablesFeature, CustomSchemaExecutes) {
    EngineController engine{};
    qilarium::assets::atomic::AtomicController atomics{engine};
    atomics.integer();

    qilarium::assets::essentials::EssentialsControllerOptions options{};
    options.variables.declarationNodeKind = "BindingDeclaration";
    options.variables.expressionNodeKind = "BindingExpression";
    options.variables.assignmentNodeKind = "BindingAssignment";
    options.variables.nameField = "identifier";
    options.variables.valueField = "initializer";

    qilarium::assets::essentials::EssentialsController essentials{engine, options};
    essentials.installStandardCore();

    const auto program{engine.parse(R"(
func main() {
    let answer = 1;
    answer = 42;
    return answer;
}
)")};

    engine.validate(*program);
    CHECK(engine.eval(*program).asInt() == 42);
}

} // namespace
