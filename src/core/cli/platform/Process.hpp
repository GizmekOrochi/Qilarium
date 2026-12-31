/** @file Process.hpp
 *  @brief Platform-dependent program discovery and process creation.
 */
#pragma once

#include <filesystem>
#include <vector>

namespace qilarium::cli::platform {

std::filesystem::path runningExecutable(const std::filesystem::path &fallback);

/** Launch the specified program directly and return its exit status. */
int execute(const std::filesystem::path &driver, const std::vector<std::filesystem::path> &arguments);

} // namespace qilarium::cli::platform
