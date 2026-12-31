/** @file main.cpp
 *  @brief Adapt process arguments and standard streams to the CLI.
 */
#include "cli/CliController.hpp"

#include <iostream>
#include <string_view>
#include <vector>

int main(int argc, char **argv) {
    const std::vector<std::string_view> arguments(argv + 1, argv + argc);
    const qilarium::cli::CliController cli{{argv[0], std::cin, std::cout, std::cerr}};
    return cli.run(arguments);
}
