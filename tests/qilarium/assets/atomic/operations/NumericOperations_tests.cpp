#include "tester.hpp"
#include "qilarium/assets/atomic/operations/NumericOperations.hpp"
#include "qilarium/assets/atomic/AtomicPattern.hpp"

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

namespace test {
    class TestNumericBinaryOperation : public qilarium::assets::atomic::operations::NumericBinaryOperationAtomic {
    public:
        TestNumericBinaryOperation(std::string id, std::string description, qilarium::assets::atomic::TokenPattern pattern, int precedence)
            : NumericBinaryOperationAtomic(std::move(id), std::move(description), std::move(pattern), precedence) {}

        Evaluator makeEvaluator() const override {
            return [](const qilarium::runtime::Value &, const qilarium::runtime::Value &) {
                return qilarium::runtime::Value::integer(0);
            };
        }
    };
} // namespace test

using qilarium::assets::atomic::operations::NumericBinaryOperationAtomic;
using qilarium::assets::atomic::operations::AddOperationAtomic;
using qilarium::assets::atomic::operations::SubtractOperationAtomic;
using qilarium::assets::atomic::operations::MultiplyOperationAtomic;
using qilarium::assets::atomic::operations::DivideOperationAtomic;
using qilarium::assets::atomic::operations::ModuloOperationAtomic;
using qilarium::assets::atomic::OperationInfo;
using qilarium::assets::atomic::TokenPattern;
using qilarium::parser::Associativity;

TEST(NumericBinaryOperationAtomic, EmptyIdThrows) {
    CHECK(throwsRuntimeError([]() { test::TestNumericBinaryOperation op("", "desc", TokenPattern::text("+"), 10); }));
}

TEST(NumericBinaryOperationAtomic, CustomConstruction) {
    test::TestNumericBinaryOperation op("custom.op", "Custom op", TokenPattern::text("^"), 15);
    OperationInfo info = op.info();
    CHECK(info.id == "custom.op");
    CHECK(info.description == "Custom op");
    CHECK(info.pattern.token == "^");
    CHECK(info.precedence == 15);
    CHECK(info.arity == qilarium::assets::atomic::OperationArity::Binary);
    CHECK(info.associativity == Associativity::Left);
    CHECK(info.capabilities.size() == 2);
    CHECK(info.capabilities[0] == "operation.numeric");
    CHECK(info.capabilities[1] == "operation.binary");
}

TEST(AddOperationAtomic, DefaultConstruction) {
    AddOperationAtomic op;
    OperationInfo info = op.info();
    CHECK(info.id == "core.op.add");
    CHECK(info.description == "Numeric addition operation");
    CHECK(info.pattern.token == "+");
    CHECK(info.precedence == 10);
}

TEST(AddOperationAtomic, CustomPattern) {
    AddOperationAtomic op(TokenPattern::text("plus"));
    OperationInfo info = op.info();
    CHECK(info.pattern.token == "plus");
}

TEST(SubtractOperationAtomic, DefaultConstruction) {
    SubtractOperationAtomic op;
    OperationInfo info = op.info();
    CHECK(info.id == "core.op.sub");
    CHECK(info.pattern.token == "-");
    CHECK(info.precedence == 10);
}

TEST(MultiplyOperationAtomic, DefaultConstruction) {
    MultiplyOperationAtomic op;
    OperationInfo info = op.info();
    CHECK(info.id == "core.op.mul");
    CHECK(info.pattern.token == "*");
    CHECK(info.precedence == 20);
}

TEST(DivideOperationAtomic, DefaultConstruction) {
    DivideOperationAtomic op;
    OperationInfo info = op.info();
    CHECK(info.id == "core.op.div");
    CHECK(info.pattern.token == "/");
    CHECK(info.precedence == 20);
}

TEST(ModuloOperationAtomic, DefaultConstruction) {
    ModuloOperationAtomic op;
    OperationInfo info = op.info();
    CHECK(info.id == "core.op.mod");
    CHECK(info.pattern.token == "%");
    CHECK(info.precedence == 20);
}

} // namespace
