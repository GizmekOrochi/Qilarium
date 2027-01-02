#include "tester.hpp"

#include <limits>

namespace {

TEST(TesterFramework, CheckEqKeepsTemporaryOwnersAlive) {
    // The flag outlives the guard so an early destruction fails deterministically.
    struct Guard {
        bool &alive;
        const bool &value() const { return alive; }
        ~Guard() { alive = false; }
    };
    bool actual{true}, expected{true};
    CHECK_EQ(Guard{actual}.value(), true);
    CHECK(!actual);
    CHECK_EQ(true, Guard{expected}.value());
    CHECK(!expected);
}

TEST(TesterFramework, CheckEqReportsBothValuesWithoutReevaluating) {
    int left{3}, right{4};
    try {
        CHECK_EQ(left++, right++);
    } catch (const ::tester::Failure &e) {
        CHECK(e.message.find("left++ = 3") != std::string::npos);
        CHECK(e.message.find("right++ = 4") != std::string::npos);
        CHECK(left == 4 && right == 5);
        return;
    }
    CHECK(false);
}

bool checkNearFails(double actual, double expected, double epsilon) {
    try {
        CHECK_NEAR(actual, expected, epsilon);
    } catch (const ::tester::Failure &) {
        return true;
    }

    return false;
}

TEST(TesterFramework, CheckNearRejectsNaNValues) {
    const double nan{std::numeric_limits<double>::quiet_NaN()};
    CHECK(checkNearFails(nan, 1.0, 0.1));
    CHECK(checkNearFails(1.0, nan, 0.1));
    CHECK(checkNearFails(nan, nan, 0.1));
}

TEST(TesterFramework, CheckNearRejectsInvalidTolerance) {
    const double nan{std::numeric_limits<double>::quiet_NaN()};
    const double inf{std::numeric_limits<double>::infinity()};
    CHECK(checkNearFails(1.0, 1.0, -0.1));
    CHECK(checkNearFails(1.0, 1.0, nan));
    CHECK(checkNearFails(1.0, 1.0, inf));
}

TEST(TesterFramework, CheckNearHandlesInfinityExplicitly) {
    const double inf{std::numeric_limits<double>::infinity()};
    CHECK(::tester::near_equal(inf, inf, 0.0));
    CHECK(::tester::near_equal(-inf, -inf, 0.0));
    CHECK(!::tester::near_equal(inf, -inf, 0.0));
    CHECK(!::tester::near_equal(inf, 1.0, 1.0));
}

TEST(TesterFramework, CheckNearAcceptsBoundaryDifference) {
    CHECK(::tester::near_equal(1.0, 1.25, 0.25));
    CHECK(!::tester::near_equal(1.0, 1.2501, 0.25));
}

} // namespace
