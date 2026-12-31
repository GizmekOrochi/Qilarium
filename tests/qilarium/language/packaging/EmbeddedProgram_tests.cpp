#include "support/Language.hpp"
#include <qilarium/language/packaging/EmbeddedProgram.hpp>

using namespace language_tests;

TEST(EmbeddedProgram, RuntimeSyntaxAndFreshState) {
    EmbeddedProgram program{{"main.qlm", R"(
        int count = 0;
        if (input()) { language.grammar.add("repeat"); }
        repeat 3 times { count++; }
        print(count);
        return count;
    )"}};
    std::istringstream input{"true\ntrue\n"};
    std::ostringstream output{};
    CHECK_EQ(program.run(input, output).asInt(), 3);
    CHECK_EQ(program.run(input, output).asInt(), 3);
    CHECK_EQ(output.str(), "3\n3\n");
}

TEST(EmbeddedProgram, NestedImportsAndDynamicNames) {
    EmbeddedProgram program{{"main.qlm", R"(string path = "sub/math.qlm"; import path; print(answer());)"},
        {{"sub/math.qlm", R"(import "../data.qlm"; export int answer() { return base + 2; })"},
         {"data.qlm", "export int base = 40;"}}};
    std::istringstream input{};
    std::ostringstream output{};
    program.run(input, output);
    CHECK_EQ(output.str(), "42\n");
}

TEST(EmbeddedProgram, RejectsInvalidAndDuplicatePaths) {
    CHECK(throws([] { EmbeddedProgram p{{"../outside.qlm", ""}}; }, "outside embedded"));
    CHECK(throws([] { EmbeddedProgram p{{"/absolute.qlm", ""}}; }, "Invalid embedded"));
    CHECK(throws([] { EmbeddedProgram p{{"main.qlm", ""}, {{"./main.qlm", ""}}}; }, "Duplicate embedded"));
}

TEST(EmbeddedProgram, NoHostFilesystemFallback) {
    std::istringstream input{};
    std::ostringstream output{};
    EmbeddedProgram missing{{"main.qlm", R"(import "not-packed.qlm";)"}};
    CHECK(throws([&] { missing.run(input, output); }, "Module not included"));
    EmbeddedProgram outside{{"main.qlm", R"(import "../not-packed.qlm";)"}};
    CHECK(throws([&] { outside.run(input, output); }, "outside embedded"));
}
