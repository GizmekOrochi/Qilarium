#include <cli/compilation/SourceBundle.hpp>
#include "support/Assertions.hpp"

using namespace qilarium::cli;

TEST(CliSourceBundle, RejectsStdin) {
    auto attempt = [] { (void)loadBundle("-", {}); };
    CHECK(rejected<std::invalid_argument>(attempt, "compile requires a source file"));
}
