/** @file Compiler.hpp
 *  @brief Coordinate bundling, launcher generation and native linking.
 */
#pragma once

#include <filesystem>
#include <vector>

namespace qilarium::cli {

struct CompileOptions {
    std::filesystem::path input{}, output{}, executable{};
    std::filesystem::path clang{"clang++"}, include{}, runtime{};
    std::vector<std::filesystem::path> modules{};
};

/** Publish the executable only after a successful link. */
std::filesystem::path compile(const CompileOptions &options);

} // namespace qilarium::cli
