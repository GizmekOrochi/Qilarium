/** @file RuntimeSdk.hpp
 *  @brief Locate runtime headers and the static library as a matching pair.
 */
#pragma once

#include <filesystem>

namespace qilarium::cli {

struct RuntimeSdk {
    std::filesystem::path include{}, library{};
};

RuntimeSdk locateSdk(const std::filesystem::path &executable, const std::filesystem::path &include,
                     const std::filesystem::path &library);

} // namespace qilarium::cli
