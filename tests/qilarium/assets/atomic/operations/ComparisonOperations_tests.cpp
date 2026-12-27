#include "tester.hpp"
#include "qilarium/assets/atomic/operations/ComparisonOperations.hpp"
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
    class TestComparisonOperation : public qilarium::assets::atomic::operations::NumericComparisonOperationAtomic {
    public:
        TestComparisonOperation(std::string id, std::string description, qilarium::assets::atomic::TokenPattern pattern)
            : NumericComparisonOperationAtomic(std::move(id), std::move(description), std::move(pattern)) {}

        Comparator makeComparator() const override {
            return [](double, double) {
                return false;
            };
        }
    };
} // namespace test

using qilarium::assets::atomic::operations::NumericComparisonOperationAtomic;
using qilarium::assets::atomic::operations::EqualOperationAtomic;
using qilarium::assets::atomic::operations::NotEqualOperationAtomic;
using qilarium::assets::atomic::operations::LessOperationAtomic;
using qilarium::assets::atomic::operations::LessEqualOperationAtomic;
using qilarium::assets::atomic::operations::GreaterOperationAtomic;
using qilarium::assets::atomic::operations::GreaterEqualOperationAtomic;
using qilarium::assets::atomic::OperationInfo;
using qilarium::assets::atomic::TokenPattern;
using qilarium::parser::Associativity;

TEST(NumericComparisonOperationAtomic, EmptyIdThrows) {
    CHECK(throwsRuntimeError([]() { test::TestComparisonOperation op("", "desc", TokenPattern::text("==")); }));
}

TEST(NumericComparisonOperationAtomic, CustomConstruction) {
    test::TestComparisonOperation op("custom.cmp", "Custom comparison", TokenPattern::text("<>"));
    OperationInfo info = op.info();
    CHECK(info.id == "custom.cmp");
    CHECK(info.description == "Custom comparison");
    CHECK(info.pattern.token == "<>");
    CHECK(info.precedence == 7);
    CHECK(info.associativity == Associativity::None);
    CHECK(info.arity == qilarium::assets::atomic::OperationArity::Binary);
    CHECK(info.capabilities[0] == "operation.comparison");
    CHECK(info.capabilities[1] == "operation.binary");
}

TEST(EqualOperationAtomic, DefaultConstruction) {
    EqualOperationAtomic op;
    OperationInfo info = op.info();
    CHECK(info.id == "core.op.eq");
    CHECK(info.description == "Numeric equality operation");
    CHECK(info.pattern.token == "==");
    CHECK(info.precedence == 7);
}

TEST(NotEqualOperationAtomic, DefaultConstruction) {
    NotEqualOperationAtomic op;
    OperationInfo info = op.info();
    CHECK(info.id == "core.op.neq");
    CHECK(info.pattern.token == "!=");
}

TEST(LessOperationAtomic, DefaultConstruction) {
    LessOperationAtomic op;
    OperationInfo info = op.info();
    CHECK(info.id == "core.op.lt");
    CHECK(info.pattern.token == "<");
}

TEST(LessEqualOperationAtomic, DefaultConstruction) {
    LessEqualOperationAtomic op;
    OperationInfo info = op.info();
    CHECK(info.id == "core.op.lte");
    CHECK(info.pattern.token == "<=");
}

TEST(GreaterOperationAtomic, DefaultConstruction) {
    GreaterOperationAtomic op;
    OperationInfo info = op.info();
    CHECK(info.id == "core.op.gt");
    CHECK(info.pattern.token == ">");
}

TEST(GreaterEqualOperationAtomic, DefaultConstruction) {
    GreaterEqualOperationAtomic op;
    OperationInfo info = op.info();
    CHECK(info.id == "core.op.gte");
    CHECK(info.pattern.token == ">=");
}

TEST(ComparisonOperations, CustomPattern) {
    EqualOperationAtomic op(TokenPattern::text("="));
    OperationInfo info = op.info();
    CHECK(info.pattern.token == "=");
}

} // namespace
