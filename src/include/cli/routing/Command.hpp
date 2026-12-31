/** @file Command.hpp
 *  @brief Contracts shared by command handlers and argument dispatch.
 */
#pragma once

#include <iosfwd>
#include <span>
#include <stdexcept>
#include <string_view>
#include <variant>

namespace qilarium::cli {

using Arguments = std::span<const std::string_view>;

struct Context {
    std::string_view executable;
    std::istream &input;
    std::ostream &output;
    std::ostream &error;
};

enum class ExitCode { Success = 0, Failure = 1, Usage = 2, Incomplete = 3 };

struct UsageError : std::invalid_argument {
    using std::invalid_argument::invalid_argument;
};

/** Handler signatures determine arity. Only commands with their own options receive a list. */
struct Command {
    using NoOperand = ExitCode (*)(const Context &);
    using OneOperand = ExitCode (*)(const Context &, std::string_view);
    using WithOptions = ExitCode (*)(const Context &, Arguments);

    std::string_view name, alias, operand, description;
    std::variant<NoOperand, OneOperand, WithOptions> handler;
    std::string_view shortcut{}; // Additional accepted spelling.
    std::string_view details{};  // Optional notes printed after the command list.
};

} // namespace qilarium::cli
