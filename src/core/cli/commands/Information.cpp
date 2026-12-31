/** @file Information.cpp
 *  @brief Render help and version without initializing the language.
 */
#include <cli/commands/Builtins.hpp>
#include <cli/routing/CommandRegistry.hpp>

#include <qilarium/Version.hpp>
#include <iomanip>
#include <sstream>

namespace qilarium::cli::builtin {

ExitCode version(const Context &context) {
    context.output << "Qilarium " << Version << '\n';
    return ExitCode::Success;
}

ExitCode help(const Context &context) {
    version(context);
    // Keep column formatting local. Hosts can reuse their output stream after help.
    std::ostringstream listing;
    listing << "\nUsage: qilarium FILE | qilarium COMMAND [ARGS]\n\n";
    for (const auto &command : commands()) {
        std::string usage{command.name};
        if (!command.alias.empty()) {
            usage += ", " + std::string(command.alias);
        }
        if (!command.operand.empty()) {
            usage += " " + std::string(command.operand);
        }
        listing << "  " << std::left << std::setw(26) << usage << command.description << '\n';
    }
    context.output << listing.str()
                   << "\nUse - for stdin or -- FILE for a filename starting with a dash.\n"
                      "Exit codes: 0 success, 1 input or language error, 2 usage, 3 incomplete check.\n";
    for (const auto &command : commands()) {
        context.output << command.details;
    }
    context.output << "Examples:\n  qilarium main.qlm\n  qilarium compile main.qlm -o app\n"
                      "  qilarium -e '6 * 7'\n  qilarium trace main.qlm\n";
    return ExitCode::Success;
}

} // namespace qilarium::cli::builtin
