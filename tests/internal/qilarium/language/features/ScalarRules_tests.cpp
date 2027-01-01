/// @file ScalarRules_tests.cpp
#include <internal/qilarium/language/features/ScalarRules.hpp>
#include "tester.hpp"

TEST(ScalarRules, HistoricalAndActiveTypesUseTheSamePromotion) {
    using namespace qilarium::language::detail;
    const ScalarInfo half{ScalarFormat::Fixed, 16, 8};
    const ScalarInfo real{ScalarFormat::Floating, 32};
    CHECK(scalarResult("+", half, real) == ResultRole::Right);
    CHECK(scalarResult("<", real, half) == ResultRole::Truth);
    CHECK(!scalarResult("&", real, half));
}
