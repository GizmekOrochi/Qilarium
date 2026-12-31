#include <cli/output/SyntaxPrinter.hpp>
#include "tester.hpp"
#include <sstream>
#include <qilarium/language/interpretation/Inspection.hpp>

using namespace qilarium::cli;

TEST(CliSyntaxPrinter, ChildrenAreIndented) {
    std::ostringstream output;
    dumpTree(output, {"Root", {}, {{"Literal", "42", {}}}});
    CHECK_EQ(output.str(), "Root\n  Literal \"42\"\n");
}
