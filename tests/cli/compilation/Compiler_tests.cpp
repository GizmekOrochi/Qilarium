#include <cli/compilation/Compiler.hpp>
#include "support/Assertions.hpp"

using namespace qilarium::cli;

TEST(CliCompiler, RejectsMissingEntryBeforeLinking) {
    auto attempt = [] { (void)compile(CompileOptions{}); };
    CHECK(rejected<std::invalid_argument>(attempt, "compile requires a source file"));
}
