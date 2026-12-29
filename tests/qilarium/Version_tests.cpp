/// @file Version_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/Version.hpp>

TEST(Version, PublicStringMatchesNumbers) {
    auto formatted{
        std::to_string(qilarium::VersionMajor) + "." + std::to_string(qilarium::VersionMinor) + "." +
        std::to_string(qilarium::VersionPatch)};
    CHECK_EQ(qilarium::Version, formatted);
}

TEST(Version, CMacrosMatchPublicAPI) {
    CHECK_EQ(qilarium::Version, QILARIUM_VERSION_STRING);
    CHECK_EQ(qilarium::VersionMajor, static_cast<unsigned>(QILARIUM_VERSION_MAJOR));
    CHECK_EQ(qilarium::VersionMinor, static_cast<unsigned>(QILARIUM_VERSION_MINOR));
    CHECK_EQ(qilarium::VersionPatch, static_cast<unsigned>(QILARIUM_VERSION_PATCH));
}
