#include <cli/output/Diagnostics.hpp>
#include "tester.hpp"
#include <sstream>
#include <stdexcept>

using namespace qilarium::cli;

TEST(CliDiagnostics, GenericExceptionGetsPrefix) {
    std::ostringstream output;
    diagnose(output, std::runtime_error{"missing file"});
    CHECK_EQ(output.str(), "Qilarium: missing file\n");
}
