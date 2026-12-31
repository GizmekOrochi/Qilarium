#include <cli/compilation/RuntimeSdk.hpp>
#include "support/Assertions.hpp"

using namespace qilarium::cli;

TEST(CliRuntimeSdk, RejectsPartialOverride) {
    auto attempt = [] { (void)locateSdk("qilarium", ".", {}); };
    CHECK(rejected<std::runtime_error>(attempt, "Invalid runtime SDK"));
}
