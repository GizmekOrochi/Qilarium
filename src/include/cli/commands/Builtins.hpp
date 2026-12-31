/** @file Builtins.hpp
 *  @brief Command entry points used by the built-in registry.
 */
#pragma once

#include <cli/routing/Command.hpp>

namespace qilarium::cli::builtin {

ExitCode help(const Context &context);
ExitCode version(const Context &context);
ExitCode run(const Context &context, std::string_view file);
ExitCode eval(const Context &context, std::string_view code);
ExitCode trace(const Context &context, std::string_view file);
ExitCode check(const Context &context, std::string_view file);
ExitCode tokens(const Context &context, std::string_view file);
ExitCode ast(const Context &context, std::string_view file);
ExitCode repl(const Context &context);
ExitCode compile(const Context &context, Arguments arguments);

} // namespace qilarium::cli::builtin
