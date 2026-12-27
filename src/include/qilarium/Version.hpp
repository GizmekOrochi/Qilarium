#pragma once

#include <string_view>

#define QILARIUM_VERSION_MAJOR 2
#define QILARIUM_VERSION_MINOR 0
#define QILARIUM_VERSION_PATCH 2
#define QILARIUM_VERSION_STRING "2.0.2"

namespace qilarium {

inline constexpr unsigned VersionMajor = QILARIUM_VERSION_MAJOR;
inline constexpr unsigned VersionMinor = QILARIUM_VERSION_MINOR;
inline constexpr unsigned VersionPatch = QILARIUM_VERSION_PATCH;
inline constexpr std::string_view Version = QILARIUM_VERSION_STRING;

} // namespace qilarium
