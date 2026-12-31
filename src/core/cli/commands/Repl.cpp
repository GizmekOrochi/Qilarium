/** @file Repl.cpp
 *  @brief Read interactive submissions, keeping multiline input separate from session state.
 */
#include <cli/commands/Builtins.hpp>
#include <cli/output/Diagnostics.hpp>
#include <cli/repl/ReplSession.hpp>

#include <qilarium/Version.hpp>
#include <qilarium/language/interpretation/Inspection.hpp>
#include <istream>
#include <ostream>
#include <utility>

namespace qilarium::cli::builtin {

ExitCode repl(const Context &context) {
    ReplSession session{context};
    std::string buffer, line;
    context.output << "Qilarium " << Version << "  (:help for commands)\n";
    for (;;) {
        context.output << (buffer.empty() ? "nc> " : "... ") << std::flush;
        if (!std::getline(context.input, line)) {
            if (buffer.empty()) {
                return ExitCode::Success;
            }
            context.error << "Qilarium: incomplete input\n";
            return ExitCode::Failure;
        }
        // :cancel is the only command accepted inside an unfinished submission.
        if (line == ":cancel") {
            buffer.clear();
            continue;
        }
        if (buffer.empty() && line.starts_with(':')) {
            if (!session.command(line)) {
                return ExitCode::Success;
            }
            continue;
        }
        if (buffer.empty() && line.find_first_not_of(" \t\r") == std::string::npos) {
            continue;
        }
        buffer += line + '\n';
        try {
            auto state = language::inputState(buffer);
            if (state == language::InputState::Incomplete) {
                continue;
            }
            if (state == language::InputState::NeedsTerminator) {
                buffer += ';';
            }
            session.evaluate(std::move(buffer));
        } catch (const std::exception &error) {
            diagnose(context.error, error);
        }
        buffer.clear();
    }
}

} // namespace qilarium::cli::builtin
