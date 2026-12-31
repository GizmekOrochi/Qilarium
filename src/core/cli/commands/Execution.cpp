/** @file Execution.cpp
 *  @brief Run a file, an inline expression or a traced program.
 */
#include <cli/commands/Builtins.hpp>
#include <cli/output/Formatting.hpp>
#include <cli/output/TracePrinter.hpp>
#include <cli/source/LocalImports.hpp>
#include <cli/source/SourceReader.hpp>

#include <qilarium/language/Language.hpp>
#include <qilarium/language/interpretation/Inspection.hpp>
#include <utility>

namespace qilarium::cli::builtin {
namespace {

enum class Report { ProgramOnly, Result, Trace };

ExitCode execute(const Context &context, const source::Source &source, Report report) {
    language::Language language{withImports(source)};
    auto vm = language.interpreter();
    vm->setInput(context.input);
    vm->setOutput(context.output);
    try {
        auto result = vm->run(source);
        if (report == Report::Result) {
            display(context.output, result);
        }
    } catch (...) {
        // A failed execution still has a useful trace, including the failing unit.
        if (report == Report::Trace) {
            printTrace(context.error, *vm, language.history());
        }
        throw;
    }
    if (report == Report::Trace) {
        printTrace(context.error, *vm, language.history());
    }
    return ExitCode::Success;
}

} // namespace

ExitCode run(const Context &context, std::string_view file) {
    return execute(context, readSource(file, context.input), Report::ProgramOnly);
}

ExitCode trace(const Context &context, std::string_view file) {
    return execute(context, readSource(file, context.input), Report::Trace);
}

ExitCode eval(const Context &context, std::string_view code) {
    std::string text{code};
    if (language::inputState(text) == language::InputState::NeedsTerminator) {
        text += "\n;";
    }
    return execute(context, {"<eval>", "<eval>", std::move(text)}, Report::Result);
}

} // namespace qilarium::cli::builtin
