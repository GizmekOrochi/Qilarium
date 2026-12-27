/// @file TypeSemantics_tests.cpp
#include "support/Assertions.hpp"
#include <qilarium/assets/types/semantics/TypeSemantics.hpp>
#include <unordered_set>
using namespace qilarium::assets::types;
using Result = OperationResolutionResult;
using Status = OperationResolutionStatus;
TEST(TypeSemanticsModel, ResolvedWithoutValueIsNotSuccess) {
    Result r;
    r.status = Status::Resolved;
    CHECK(!r.ok());
}
TEST(TypeSemanticsModel, ExactResolutionPreservesResult) {
    auto r = Result::resolved({TypeId{"bool"}});
    CHECK(r.ok());
    CHECK(r.resolution->exact());
    CHECK_EQ(r.resolution->result.name, "bool");
}
TEST(TypeSemanticsModel, ConversionPreventsExactMatch) {
    OperationResolution r;
    r.conversions.push_back({1, TypeId{"u4"}, TypeId{"u8"}});
    CHECK(!r.exact());
}
TEST(TypeSemanticsModel, AmbiguityPreservesCandidatesAndCosts) {
    auto r = Result::ambiguous("tie", {{{TypeId{"a"}}, TypeId{"b"}, 2},
                                       {{TypeId{"c"}}, TypeId{"d"}, 2}});
    CHECK(!r.ok());
    CHECK(!r.resolution);
    CHECK(r.status == Status::Ambiguous);
    CHECK_EQ(r.diagnostic.candidates.size(), 2u);
    CHECK_EQ(r.diagnostic.candidates[1].conversionCost, 2u);
    CHECK_EQ(r.diagnostic.candidates[0].result.name, "b");
}
TEST(TypeSemanticsModel, FailedResolutionRetainsReason) {
    for (auto r : {Result::invalidArity("why"), Result::noMatch("why"),
                   Result::unknownOperand("why"), Result::invalidConfiguration("why")}) {
        CHECK(!r.ok());
        CHECK(!r.resolution);
        CHECK_EQ(r.diagnostic.message, "why");
    }
    CHECK(Result::invalidArity().status == Status::InvalidArity);
    CHECK(Result::unknownOperand().status == Status::UnknownOperand);
    CHECK(Result::noMatch().status == Status::NoMatch);
    CHECK(Result::invalidConfiguration().status == Status::InvalidConfiguration);
}
