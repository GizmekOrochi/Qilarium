/// @file Version_tests.cpp
#include "support/Assertions.hpp"
#include <novac/Version.hpp>

TEST(Version, PublicStringMatchesNumbers) {
    auto formatted=std::to_string(novac::VersionMajor)+"."+std::to_string(novac::VersionMinor)+"."+std::to_string(novac::VersionPatch);
    CHECK_EQ(novac::Version,formatted);
}
TEST(Version, CMacrosMatchPublicAPI) {
    CHECK_EQ(novac::Version,NOVAC_VERSION_STRING);
    CHECK_EQ(novac::VersionMajor,static_cast<unsigned>(NOVAC_VERSION_MAJOR));
    CHECK_EQ(novac::VersionMinor,static_cast<unsigned>(NOVAC_VERSION_MINOR));
    CHECK_EQ(novac::VersionPatch,static_cast<unsigned>(NOVAC_VERSION_PATCH));
}
