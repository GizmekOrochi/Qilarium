/** @file Diagnostics.hpp
 *  @brief Report language diagnostics and ordinary exceptions through the selected stream.
 */
#pragma once

#include <exception>
#include <iosfwd>

namespace qilarium::cli {

void diagnose(std::ostream &out, const std::exception &error);

} // namespace qilarium::cli
