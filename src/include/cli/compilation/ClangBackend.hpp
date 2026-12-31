/** @file ClangBackend.hpp
 *  @brief Build native launchers with the Clang C++ driver.
 */
#pragma once

#include <cli/compilation/RuntimeSdk.hpp>

namespace qilarium::cli {

/** @brief Compile and link a C++ launcher. No command shell is involved. */
class ClangBackend {
public:
    explicit ClangBackend(std::filesystem::path driver);
    void build(const std::filesystem::path &source, const std::filesystem::path &output, const RuntimeSdk &sdk) const;

private:
    std::filesystem::path driver_;
};

} // namespace qilarium::cli
