#include <cli/source/LocalImports.hpp>
#include "tester.hpp"
#include <qilarium/language/Language.hpp>

using namespace qilarium::cli;

TEST(CliLocalImports, OnlyFilesInstallLocalResolver) {
    auto input = withImports({"<stdin>", "<stdin>", ""});
    auto file = withImports({"main.qlm", "main.qlm", ""});
    CHECK(!input.features().contains("cli.modules"));
    CHECK(file.features().contains("cli.modules"));
}
