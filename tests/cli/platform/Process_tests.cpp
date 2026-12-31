#include <cli/platform/Process.hpp>
#include "tester.hpp"

using namespace qilarium::cli;

TEST(CliProcess, ResolvesRunningBinary) {
    auto executable = platform::runningExecutable("qilarium_tests");
    CHECK(executable.is_absolute());
    CHECK(!executable.filename().empty());
}
