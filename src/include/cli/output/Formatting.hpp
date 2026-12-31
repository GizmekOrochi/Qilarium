/** @file Formatting.hpp
 *  @brief Escape source excerpts and print non-void results.
 */
#pragma once

#include <iosfwd>
#include <string>
#include <string_view>

namespace qilarium::runtime {
class Value;
} // namespace qilarium::runtime

namespace qilarium::cli {

std::string escaped(std::string_view text);
void display(std::ostream &out, const runtime::Value &value);

} // namespace qilarium::cli
