#include <cli/repl/ReplSession.hpp>
#include "tester.hpp"
#include <sstream>

using namespace qilarium::cli;

TEST(CliReplSession, ResetClearsHistory) {
    std::istringstream input;
    std::ostringstream output, error;
    Context context{"qilarium", input, output, error};
    ReplSession session{context};
    CHECK(session.command(":reset"));
    CHECK(session.command(":history"));
    CHECK_EQ(output.str(), "Language history\nV0  standard\n");
    CHECK(!session.command(":quit"));
}
