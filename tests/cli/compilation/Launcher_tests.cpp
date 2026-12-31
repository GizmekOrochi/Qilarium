#include <cli/compilation/Launcher.hpp>
#include "tester.hpp"
#include <sstream>

using namespace qilarium::cli;

TEST(CliLauncher, EncodesEmbeddedNulls) {
    std::ostringstream output;
    writeLauncher(output, {"main.qlm", std::string{"A\0B", 3}}, {});
    CHECK(output.str().find("65,0,66,0}") != std::string::npos);
}
