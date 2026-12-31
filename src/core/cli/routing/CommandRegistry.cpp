/** @file CommandRegistry.cpp
 *  @brief Resolve command aliases, file shorthand and the option terminator.
 */
#include <cli/routing/CommandRegistry.hpp>
#include <cli/commands/Builtins.hpp>
#include <cli/commands/CompileArguments.hpp>

#include <string>

namespace qilarium::cli {
namespace {

constexpr Command catalog[]{
    {"run", "--language", "FILE", "Execute Qilarium (also the default for a file)", builtin::run},
    {"compile",
     "",
     "FILE [OPTIONS]",
     "Build an executable with the embedded runtime (Clang)",
     builtin::compile,
     {},
     compileHelp},
    {"eval", "--eval", "CODE", "Evaluate inline code and display its result (-e)", builtin::eval, "-e"},
    {"check", "", "FILE", "Check static syntax without running the program", builtin::check},
    {"tokens", "", "FILE", "List V0 tokens with line and column", builtin::tokens},
    {"ast", "", "FILE", "Show the static syntax tree and deferred regions", builtin::ast},
    {"trace", "", "FILE", "Execute and trace units and language revisions to stderr", builtin::trace},
    {"repl", "", "", "Open an interactive session", builtin::repl},
    {"--version", "-v", "", "Print the project version", builtin::version},
    {"--help", "-h", "", "Show this help", builtin::help, "help"},
};

ExitCode invoke(const Command &command, const Context &context, Arguments operands) {
    if (auto handler = std::get_if<Command::WithOptions>(&command.handler)) {
        return (*handler)(context, operands);
    }
    if (auto handler = std::get_if<Command::OneOperand>(&command.handler)) {
        if (!operands.empty() && operands.front() == "--") {
            operands = operands.subspan(1);
        }
        if (operands.size() == 1) {
            return (*handler)(context, operands.front());
        }
    } else if (operands.empty()) {
        return std::get<Command::NoOperand>(command.handler)(context);
    }
    throw UsageError("usage: qilarium " + std::string(command.name) + " " + std::string(command.operand));
}

} // namespace

std::span<const Command> commands() noexcept {
    return catalog;
}

ExitCode dispatch(const Context &context, Arguments arguments) {
    if (arguments.empty()) {
        return builtin::help(context);
    }
    auto name = arguments.front();
    if (name == "--" && arguments.size() == 2) {
        return builtin::run(context, arguments[1]);
    }
    for (const auto &command : commands()) {
        if (name == command.name || (!name.empty() && (name == command.alias || name == command.shortcut))) {
            return invoke(command, context, arguments.subspan(1));
        }
    }
    if (name.starts_with('-') && name != "-") {
        throw UsageError("unknown option " + std::string(name));
    }
    if (arguments.size() != 1 || name.empty()) {
        throw UsageError("expected one file or a command");
    }
    return builtin::run(context, name);
}

} // namespace qilarium::cli
