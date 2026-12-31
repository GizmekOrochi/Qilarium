#include <cli/output/TracePrinter.hpp>
#include "tester.hpp"
#include <sstream>
#include <qilarium/language/standard/StandardLanguage.hpp>
#include <qilarium/language/versioning/VersionHistory.hpp>

using namespace qilarium::cli;

TEST(CliTracePrinter, NewHistoryStartsAtV0) {
    std::ostringstream output;
    qilarium::language::VersionHistory history{qilarium::language::standardLanguage()};
    printHistory(output, history);
    CHECK_EQ(output.str(), "Language history\nV0  standard\n");
}
