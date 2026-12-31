/** @file SourceReader.hpp
 *  @brief Read original source bytes with a canonical identity and a display name.
 */
#pragma once

#include <qilarium/engine/source/Source.hpp>
#include <filesystem>
#include <iosfwd>
#include <string>
#include <string_view>

namespace qilarium::cli {

std::string readBytes(const std::filesystem::path &path);
source::Source readFile(const std::filesystem::path &path);
source::Source readSource(std::string_view operand, std::istream &input);

/** Both inputs must already be canonical, so symlinks cannot escape the root check. */
std::filesystem::path relativeToRoot(const std::filesystem::path &file, const std::filesystem::path &root);

} // namespace qilarium::cli
