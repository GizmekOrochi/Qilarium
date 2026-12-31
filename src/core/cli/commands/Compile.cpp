/** @file Compile.cpp
 *  @brief Hand validated compilation requests to the packaging pipeline.
 */
#include <cli/commands/Builtins.hpp>
#include <cli/commands/CompileArguments.hpp>
#include <cli/compilation/Compiler.hpp>

#include <ostream>

namespace qilarium::cli::builtin {

ExitCode compile(const Context &context, Arguments arguments) {
    if (arguments.size() == 1 && (arguments.front() == "--help" || arguments.front() == "-h")) {
        return help(context);
    }
    auto options = parseCompileOptions(context.executable, arguments);
    auto output = cli::compile(options);
    context.output << "Compiled " << output.string() << '\n';
    return ExitCode::Success;
}

} // namespace qilarium::cli::builtin
