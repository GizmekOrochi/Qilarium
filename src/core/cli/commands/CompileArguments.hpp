/** @file CompileArguments.hpp
 *  @brief CLI syntax and help for the native packaging command.
 */
#pragma once

#include "../compilation/Compiler.hpp"
#include "../routing/Command.hpp"

namespace qilarium::cli {

inline constexpr std::string_view compileHelp =
    "Compile options: -o FILE, --module FILE (relative to entry), --clang PATH,\n"
    "                 --include DIR and --runtime LIB (override SDK together).\n";

/** Parse compile's operands only. All errors are reported before reading files. */
CompileOptions parseCompileOptions(std::string_view executable, Arguments arguments);

} // namespace qilarium::cli
