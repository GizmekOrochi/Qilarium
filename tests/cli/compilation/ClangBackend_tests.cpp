#include <cli/compilation/ClangBackend.hpp>
#include "support/Assertions.hpp"

using namespace qilarium::cli;

TEST(CliClangBackend, RefusesEmptyDriver) {
    auto attempt = [] { (void)ClangBackend{std::filesystem::path{}}; };
    CHECK(rejected<std::invalid_argument>(attempt, "Missing Clang driver"));
}
