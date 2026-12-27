/**
 * @file runtime_signal_tests.cpp
 * @brief Priorité et consommation des signaux du contexte.
 */
#include "qilarium/engine/execution/RuntimeContext.hpp"
#include "support/Runtime.hpp"

#include <string>
#include <utility>

namespace {

using qilarium::runtime::ControlSignal;
using qilarium::runtime::RuntimeContext;
using qilarium::runtime::RuntimeRegistry;
using qilarium::runtime::Value;
using qilarium::runtime::test::throwsRuntimeError;

} // namespace

/// @brief Consomme exactement une fois la valeur de retour.
TEST(RuntimeContext, ReturnValueLifecycle) {
    RuntimeRegistry registry{};
    RuntimeContext context{registry};

    CHECK(!context.hasReturn());

    context.returnValue(Value::integer(42));

    CHECK(context.hasReturn());

    Value value{context.takeReturn()};

    CHECK(value.asInt() == 42);
    CHECK(!context.hasReturn());
    CHECK(context.takeReturn().toString() == "void");
}

/// @brief Conserve un signal personnalisé pendant une tentative de lecture de retour.
TEST(RuntimeContext, SupportsLanguageDefinedControlSignals) {
    RuntimeRegistry registry{};
    RuntimeContext context{registry};

    const qilarium::ids::ControlSignalKind retry{"test.retry"};
    context.signal({retry, Value::integer(7)});

    CHECK(context.hasSignal());
    CHECK(context.hasSignal(retry));
    CHECK(!context.hasReturn());
    CHECK(context.takeReturn().toString() == "void");
    CHECK(context.hasSignal(retry));

    const ControlSignal signal{context.takeSignal()};
    CHECK(signal.kind.value == "test.retry");
    CHECK_EQ(signal.payload.asInt(), 7);
    CHECK(!context.hasSignal());
}

/// @brief Vérifie qu’un transfert concurrent laisse le premier résultat intact.
TEST(RuntimeContext, RejectsOverwritingPendingControlSignal) {
    RuntimeRegistry registry{};
    RuntimeContext context{registry};

    const qilarium::ids::ControlSignalKind first{"test.first"};
    const qilarium::ids::ControlSignalKind second{"test.second"};
    context.signal({first, Value::integer(1)});

    CHECK(throwsRuntimeError([&] {
        context.signal({second, Value::integer(2)});
    }));
    CHECK(context.hasSignal(first));
    CHECK_EQ(context.controlSignal().payload.asInt(), 1);
}

/// @brief Rejette l’absence de signal lors d’une lecture stricte et un identifiant vide à l’émission.
TEST(RuntimeContext, MissingAndInvalidSignalsLeaveStateEmpty) {
    RuntimeRegistry registry;
    RuntimeContext context{registry};
    CHECK(throwsRuntimeError([&] { context.controlSignal(); },
                             "RuntimeContext::controlSignal: no control-flow signal is pending"));
    CHECK(throwsRuntimeError([&] { context.takeSignal(); },
                             "RuntimeContext::takeSignal: no control-flow signal is pending"));
    CHECK(throwsRuntimeError([&] { context.signal(ControlSignal{}); },
                             "RuntimeContext::signal: signal kind cannot be empty"));
    CHECK(!context.hasSignal());
}

/// @brief Distingue un retour explicite sans valeur de l’absence de signal.
TEST(RuntimeContext, VoidReturnStillBlocksOtherSignals) {
    RuntimeRegistry registry;
    RuntimeContext context{registry};
    context.returnValue(Value::voidValue());
    CHECK(context.hasReturn());
    CHECK(throwsRuntimeError([&] { context.returnValue(Value::integer(42)); }));
    CHECK(context.hasReturn());
    CHECK_EQ(context.takeReturn().toString(), "void");
    CHECK(!context.hasSignal());
}

/// @brief Un signal arbitraire conserve sa charge utile au travers d’un dépilement.
TEST(RuntimeContext, SignalSurvivesScopeAndFailedReturn) {
    RuntimeRegistry registry;
    RuntimeContext context{registry};
    const qilarium::ids::ControlSignalKind retry{"custom.retry"};
    const std::string payload(4096, 'z');
    context.pushScope();
    context.signal({retry, Value::string(payload)});
    context.popScope();
    CHECK(throwsRuntimeError([&] { context.returnValue(Value::integer(1)); },
                             "RuntimeContext::signal: cannot raise 'return' while control signal "
                             "'custom.retry' is pending"));
    CHECK_EQ(context.takeReturn().toString(), "void");
    CHECK(context.hasSignal(retry));
    CHECK_EQ(context.takeSignal().payload.toString(), payload);
    CHECK(!context.hasSignal());
    context.returnValue(Value::string(payload));
    CHECK_EQ(context.takeReturn().toString(), payload);
    CHECK(!context.hasSignal());
}
