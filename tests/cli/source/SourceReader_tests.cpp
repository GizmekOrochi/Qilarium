/** @file SourceReader_tests.cpp
 *  @brief Check source identity and the path rules shared by run and compile.
 */
#include "cli/source/SourceReader.hpp"
#include "tester.hpp"

#include <sstream>

using namespace qilarium::cli;

TEST(CliSourceReader, StdinPreservesAllBytes) {
    const std::string bytes{"a\0b\r\n", 5};
    std::istringstream input{bytes};
    const auto source = readSource("-", input);
    CHECK_EQ(source.id, "<stdin>");
    CHECK_EQ(source.name, "<stdin>");
    CHECK_EQ(source.text, bytes);
}

TEST(CliSourceReader, OnlyDescendantsStayInsideRoot) {
    const auto root = std::filesystem::current_path() / "project";
    CHECK_EQ(relativeToRoot(root / "sub" / "module.qlm", root).generic_string(), "sub/module.qlm");
    CHECK(relativeToRoot(root.parent_path() / "other.qlm", root).empty());
    CHECK(relativeToRoot(root.parent_path() / "project2" / "module.qlm", root).empty());
}
