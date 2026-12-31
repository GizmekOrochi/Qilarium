/** @file Formatting_tests.cpp
 *  @brief Formatting shared by tokens, syntax trees, traces and interactive evaluation.
 */
#include "cli/output/Formatting.hpp"
#include "tester.hpp"

#include <qilarium/engine/execution/Value.hpp>
#include <sstream>

TEST(CliFormatting, QuotingPreservesEscapesAndControlBytes) {
    const auto actual{qilarium::cli::escaped("\n\r\t\"\\\x01\x7f")};
    constexpr auto expected{R"("\n\r\t\"\\\x01\x7f")"};
    CHECK_EQ(actual, expected);
    CHECK_EQ(qilarium::cli::escaped(""), "\"\"");
}

TEST(CliFormatting, VoidDoesNotPrintAnExtraLine) {
    std::ostringstream output;
    qilarium::cli::display(output, qilarium::runtime::Value::voidValue());
    qilarium::cli::display(output, qilarium::runtime::Value::integer(42));
    CHECK_EQ(output.str(), "42\n");
}
