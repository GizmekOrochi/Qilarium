#include <cli/commands/Builtins.hpp>
#include "tester.hpp"
#include <sstream>

using namespace qilarium::cli;

TEST(CliBuiltins, VersionUsesProvidedOutput) {
    std::istringstream input;
    std::ostringstream output, error;
    Context context{"qilarium", input, output, error};
    CHECK(builtin::version(context) == ExitCode::Success);
    CHECK(output.str().starts_with("Qilarium "));
    CHECK(error.str().empty());
}
