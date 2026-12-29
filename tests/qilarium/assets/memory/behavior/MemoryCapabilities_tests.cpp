/// @file MemoryCapabilities_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/assets/memory/behavior/MemoryCapabilities.hpp>

#include "support/Memory.hpp"

using namespace memory_tests;

namespace {

struct Flag : MemoryCapability {};

struct DerivedFlag : Flag {};

} // namespace

TEST(MemoryCapabilities, LookupUsesRegisteredInterface) {
    MemoryCapabilitySet caps{};
    auto &impl{caps.emplace<Flag, DerivedFlag>()};
    CHECK(caps.has<Flag>());
    CHECK(!caps.has<DerivedFlag>());
    CHECK(std::as_const(caps).get<Flag>() == &impl);
}

TEST(MemoryCapabilities, ReplacementDoesNotChangeCount) {
    MemoryCapabilitySet caps{};
    caps.emplace<Flag>();
    caps.emplace<Flag, DerivedFlag>();
    CHECK_EQ(caps.size(), 1u);
    CHECK(dynamic_cast<DerivedFlag *>(caps.get<Flag>()));
}

TEST(MemoryCapabilities, EraseOnlyAffectsOneInterface) {
    MemoryCapabilitySet caps{};
    caps.emplace<Flag>();
    caps.emplace<DerivedFlag>();
    caps.erase<Flag>();
    CHECK(!caps.get<Flag>());
    CHECK(caps.has<DerivedFlag>());
    caps.clear();
    CHECK(caps.empty());
}

TEST(MemoryCapabilities, FreezeRejectsAllRegistryWrites) {
    MemoryCapabilitySet caps{};
    caps.emplace<Flag>();
    caps.freeze();
    CHECK(rejected([&] { caps.emplace<Flag>(); }));
    CHECK(rejected([&] { caps.erase<Flag>(); }));
    CHECK(rejected([&] { caps.clear(); }));
    CHECK(caps.has<Flag>());
}
