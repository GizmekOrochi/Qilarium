/** @file CompileArguments_tests.cpp
 *  @brief Validate compiler options without requiring a toolchain or an input file.
 */
#include "cli/commands/CompileArguments.hpp"
#include "support/Assertions.hpp"

#include <initializer_list>

using namespace qilarium::cli;

TEST(CliCompileOptions, OptionsAndRepeatedModules) {
    const std::string_view args[]{"--",        "-main.qlm",  "--module",  "one.qlm", "-o",       "dir/exe with spaces",
                                  "--clang",   "clang++-19", "--include", "headers", "--module", "two.qlm",
                                  "--runtime", "lib.a"};
    auto options = parseCompileOptions("bin/qilarium", args);
    CHECK_EQ(options.executable.generic_string(), "bin/qilarium");
    CHECK_EQ(options.input.generic_string(), "-main.qlm");
    CHECK_EQ(options.output.generic_string(), "dir/exe with spaces");
    CHECK_EQ(options.modules.size(), 2u);
    CHECK_EQ(options.modules[0].generic_string(), "one.qlm");
    CHECK_EQ(options.modules[1].generic_string(), "two.qlm");
    CHECK_EQ(options.clang.generic_string(), "clang++-19");
    CHECK_EQ(options.include.generic_string(), "headers");
    CHECK_EQ(options.runtime.generic_string(), "lib.a");
}

TEST(CliCompileOptions, MinimalInvocationKeepsClangAsDefault) {
    const std::string_view args[]{"main.qlm"};
    auto options = parseCompileOptions("qilarium", args);
    CHECK_EQ(options.clang.generic_string(), "clang++");
    CHECK(options.output.empty());
    CHECK(options.modules.empty());
}

TEST(CliCompileOptions, RejectsInvalidCombinationsBeforeOpeningFiles) {
    auto invalid = [](std::initializer_list<std::string_view> args) {
        return rejected<UsageError>([&] { parseCompileOptions("qilarium", args); }, "usage: qilarium compile");
    };
    CHECK(invalid({}));
    CHECK(invalid({"--"}));
    CHECK(invalid({"-bad.qlm"}));
    CHECK(invalid({"main.qlm", "-o"}));
    CHECK(invalid({"main.qlm", "-o", "one", "-o", "two"}));
    CHECK(invalid({"main.qlm", "--module", ""}));
    CHECK(invalid({"main.qlm", "--clang", "a", "--clang", "b"}));
    CHECK(invalid({"main.qlm", "--include", "headers"}));
    CHECK(invalid({"main.qlm", "--runtime", "lib.a"}));
    CHECK(invalid({"main.qlm", "--unknown", "value"}));
}
