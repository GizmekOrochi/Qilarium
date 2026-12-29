/// @file Programs.hpp
/// @brief Evaluate each snippet in its own session. Check both value and storage category.
#pragma once

#include "tester.hpp"

#include <cstdint>

namespace programs {

void integer(const char *code, std::int64_t expected);
void decimal(const char *code, double expected);
void boolean(const char *code, bool expected);
void text(const char *code, const char *expected);
void output(const char *code, const char *expected);
void rejects(const char *code, const char *reason);

} // namespace programs
