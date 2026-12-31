#include <cli/routing/Command.hpp>
#include "tester.hpp"

#include <sstream>

using namespace qilarium::cli;

TEST(CliCommand, ContextRoutesDiagnosticsSeparately) {
    std::istringstream input;
    std::ostringstream output, error;
    Context context{"qilarium", input, output, error};
    context.output << "result";
    context.error << "diagnostic";
    CHECK_EQ(output.str(), "result");
    CHECK_EQ(error.str(), "diagnostic");
}
