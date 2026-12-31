/** @file CliController.cpp
 *  @brief Convert command outcomes and diagnostics to process exit codes.
 */
#include <cli/CliController.hpp>
#include <cli/routing/CommandRegistry.hpp>
#include <cli/output/Diagnostics.hpp>

#include <ostream>

namespace qilarium::cli {

int CliController::run(Arguments arguments) const {
    try {
        return static_cast<int>(dispatch(context_, arguments));
    } catch (const UsageError &error) {
        context_.error << "Qilarium: " << error.what() << "\nTry 'qilarium --help'.\n";
        return static_cast<int>(ExitCode::Usage);
    } catch (const std::exception &error) {
        diagnose(context_.error, error);
        return static_cast<int>(ExitCode::Failure);
    }
}

} // namespace qilarium::cli
