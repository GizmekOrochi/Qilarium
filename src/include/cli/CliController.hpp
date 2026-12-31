/** @file CliController.hpp
 *  @brief Entry point for the command line, independent of process-global streams.
 */
#pragma once

#include <cli/routing/Command.hpp>

namespace qilarium::cli {

class CliController {
public:
    /** The caller owns the executable name and streams for the controller's lifetime. */
    explicit CliController(Context context) : context_{context} {}

    /** Arguments exclude argv[0]. A call creates no persistent interpreter state. */
    int run(Arguments arguments) const;

private:
    Context context_;
};

} // namespace qilarium::cli
