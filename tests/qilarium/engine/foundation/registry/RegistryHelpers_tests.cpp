/// @file RegistryHelpers_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/engine/foundation/registry/RegistryHelpers.hpp>
#include <Qilarium.hpp>
using namespace qilarium;
#include <map>

using namespace registry;

TEST(RegistryHelpers, ErrorDoesNotReplaceOldValue) {
    std::map<std::string, int> registry{{"x", 7}};
    CHECK(rejected([&] { registerEntry(registry, "x", 3, DuplicatePolicy::Error, "plugin"); }, "plugin"));
    CHECK_EQ(registry.at("x"), 7);
}

TEST(RegistryHelpers, IgnoreAndReplaceHaveDifferentStatus) {
    std::map<std::string, int> registry{};
    CHECK(registerEntry(registry, "x", 1, DuplicatePolicy::Ignore, "test") == RegisterStatus::Inserted);
    CHECK(registerEntry(registry, "x", 2, DuplicatePolicy::Ignore, "test") == RegisterStatus::Ignored);
    CHECK_EQ(registry.at("x"), 1);
    CHECK(registerEntry(registry, "x", 2, DuplicatePolicy::Replace, "test") == RegisterStatus::Replaced);
    CHECK_EQ(registry.at("x"), 2);
}

TEST(RegistryHelpers, SupportsMoveOnlyEntries) {
    std::map<std::string, std::unique_ptr<int>> registry{};
    registerEntry(registry, "x", std::make_unique<int>(3), DuplicatePolicy::Error, "test");
    registerEntry(registry, "x", std::make_unique<int>(8), DuplicatePolicy::Replace, "test");
    CHECK_EQ(*registry.at("x"), 8);
}
