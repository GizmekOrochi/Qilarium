/** @file CliController_tests.cpp
 *  @brief Drive the CLI in memory with independent program and diagnostic streams.
 */
#include "cli/CliController.hpp"
#include "tester.hpp"

#include <initializer_list>
#include <sstream>

namespace {

struct Result {
    int status;
    std::string output, error;
};

Result invoke(std::initializer_list<std::string_view> arguments, std::string input = {}) {
    std::istringstream in{input};
    std::ostringstream out, error;
    const qilarium::cli::CliController cli{{"qilarium", in, out, error}};
    int status = cli.run(arguments);
    return {status, out.str(), error.str()};
}

} // namespace

TEST(CliController, EvalReadsTheInjectedInput) {
    auto result = invoke({"-e", R"(print(input()); 6 * 7)"}, "hello\n");
    CHECK_EQ(result.status, 0);
    CHECK_EQ(result.output, "hello\n42\n");
    CHECK(result.error.empty());
}

TEST(CliController, IncompleteInspectionDoesNotExecuteTheProgram) {
    const std::string code{R"(language.grammar.add("repeat"); repeat 2 times { print(7); })"};
    auto check = invoke({"check", "-"}, code);
    auto tree = invoke({"ast", "--", "-"}, code);
    CHECK_EQ(check.status, 3);
    CHECK_EQ(tree.status, 0);
    CHECK(check.output.empty());
    CHECK(tree.output.find("Deferred") != std::string::npos);
    CHECK_EQ(check.error, tree.error);
    CHECK(check.error.find("partial V0 analysis") != std::string::npos);
}

TEST(CliController, FailedTracePrecedesTheDiagnostic) {
    auto trace = invoke({"trace", "-"}, "print(5);\nint n=1/0;");
    CHECK_EQ(trace.status, 1);
    CHECK_EQ(trace.output, "5\n");
    CHECK(trace.error.find("<stdin>:2") != std::string::npos);
    CHECK(trace.error.find("Active V0") < trace.error.find("Division by zero"));
    CHECK(trace.error.find("Division by zero") != std::string::npos);
}

TEST(CliController, ReplResetRebindsItsStreams) {
    auto result = invoke({"repl"}, "int x=1\n:reset\nprint(input());\nhello\nx\n6*7\n:q\n");
    CHECK_EQ(result.status, 0);
    CHECK(result.output.find("nc> hello\n") != std::string::npos);
    CHECK(result.output.find("nc> 42\n") != std::string::npos);
    CHECK(result.error.find("Unknown name x") != std::string::npos);
}

TEST(CliController, SessionsAndErrorsAreLocalToEachInvocation) {
    std::istringstream in;
    std::ostringstream out, error;
    const qilarium::cli::CliController cli{{"qilarium", in, out, error}};
    const std::string_view declare[]{"eval", "int n=6; n*7;"};
    const std::string_view lookup[]{"--eval", "n"};
    const std::string_view invalid[]{"--version", "extra"};
    CHECK_EQ(cli.run(declare), 0);
    CHECK_EQ(cli.run(lookup), 1);
    CHECK_EQ(cli.run(invalid), 2);
    CHECK(out.str().ends_with("42\n"));
    CHECK(error.str().find("Unknown name n") != std::string::npos);
    CHECK(error.str().find("usage: qilarium --version") != std::string::npos);
}

TEST(CliController, HelpAliasesAndCompileHelpAreConsistent) {
    auto help = invoke({});
    CHECK_EQ(help.status, 0);
    CHECK(help.error.empty());
    CHECK_EQ(invoke({"help"}).output, help.output);
    CHECK_EQ(invoke({"-h"}).output, help.output);
    CHECK_EQ(invoke({"compile", "--help"}).output, help.output);
    CHECK_EQ(invoke({"compile", "-h"}).output, help.output);
    CHECK_EQ(invoke({"compile", "--help", "extra"}).status, 2);
}
