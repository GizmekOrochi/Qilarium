/** @file CommandRegistry.hpp
 *  @brief One ordered catalog for command lookup, usage and help.
 */
#pragma once

#include <cli/routing/Command.hpp>

namespace qilarium::cli {

std::span<const Command> commands() noexcept;
ExitCode dispatch(const Context &context, Arguments arguments);

} // namespace qilarium::cli
