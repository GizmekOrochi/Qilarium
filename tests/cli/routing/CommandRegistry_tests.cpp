/** @file CommandRegistry_tests.cpp
 *  @brief Exercise invariants of the command catalog independently from the process.
 */
#include "cli/routing/CommandRegistry.hpp"
#include "cli/CliController.hpp"
#include "tester.hpp"

#include <set>
#include <sstream>

using namespace qilarium::cli;

TEST(CliRegistry, EverySpellingIsUnique) {
    std::set<std::string_view> names;
    for (const Command &command : commands()) {
        CHECK(!command.name.empty());
        CHECK(!command.description.empty());
        CHECK(names.insert(command.name).second);
        for (auto alias : {command.alias, command.shortcut}) {
            if (!alias.empty()) {
                CHECK(names.insert(alias).second);
            }
        }
        CHECK(command.operand.empty() == std::holds_alternative<Command::NoOperand>(command.handler));
        CHECK(std::visit([](auto fn) { return fn != nullptr; }, command.handler));
    }
}

TEST(CliRegistry, InvalidArityNeverConsumesInput) {
    for (const auto &command : commands()) {
        std::istringstream in{"leave this alone"};
        std::ostringstream out, error;
        const CliController cli{{"qilarium", in, out, error}};
        const std::string_view args[]{command.name, "extra"};
        Arguments arguments{args};
        if (!command.operand.empty()) {
            arguments = arguments.first(1);
        }
        CHECK_EQ(cli.run(arguments), 2);
        CHECK(out.str().empty());
        CHECK(error.str().find("usage: qilarium " + std::string(command.name)) != std::string::npos);
        CHECK_EQ(in.peek(), 'l');
    }
}
