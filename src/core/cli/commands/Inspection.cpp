/** @file Inspection.cpp
 *  @brief Inspect V0 syntax without executing code, resolving imports or reading program data.
 */
#include <cli/commands/Builtins.hpp>
#include <cli/output/SyntaxPrinter.hpp>
#include <cli/source/SourceReader.hpp>

#include <qilarium/language/interpretation/Inspection.hpp>
#include <qilarium/language/standard/StandardLanguage.hpp>
#include <qilarium/language/versioning/VersionHistory.hpp>
#include <ostream>

namespace qilarium::cli::builtin {
namespace {

enum class InspectionMode { Check, Tree };

ExitCode analyze(const Context &context, std::string_view file, InspectionMode mode) {
    auto source = readSource(file, context.input);
    language::VersionHistory history{language::standardLanguage()};
    auto report = language::inspect(source, *history.prepare(history.root()));
    if (mode == InspectionMode::Tree) {
        dumpTree(context.output, report.root);
    }
    if (report.deferred) {
        context.error << source.name << ": partial V0 analysis, " << report.deferred
                      << " region(s) require runtime syntax\n";
        return mode == InspectionMode::Check ? ExitCode::Incomplete : ExitCode::Success;
    }
    if (mode == InspectionMode::Check) {
        context.output << source.name << ": syntax OK (V0)\n";
    }
    return ExitCode::Success;
}

} // namespace

ExitCode tokens(const Context &context, std::string_view file) {
    auto source = readSource(file, context.input);
    language::VersionHistory history{language::standardLanguage()};
    dumpTokens(context.output, source, *history.prepare(history.root()));
    return ExitCode::Success;
}

ExitCode check(const Context &context, std::string_view file) {
    return analyze(context, file, InspectionMode::Check);
}

ExitCode ast(const Context &context, std::string_view file) {
    return analyze(context, file, InspectionMode::Tree);
}

} // namespace qilarium::cli::builtin
