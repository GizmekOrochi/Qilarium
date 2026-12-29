/// @file Metadata_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/engine/foundation/Metadata.hpp>
#include <Qilarium.hpp>

using namespace qilarium;
using metadata::MetadataStore;

TEST(Metadata, WrongTypeIsNotAConversion) {
    MetadataStore m{};
    m.set("size", 42);
    CHECK(!m.get<double>("size"));
    CHECK(rejected([&] { m.require<double>("size"); }, "size"));
}

TEST(Metadata, ReplacingChangesStoredType) {
    MetadataStore m{};
    m.set("a", 1);
    m.emplace<std::string>("a", 4, 'x');
    CHECK_EQ(m.size(), 1u);
    CHECK_EQ(m.require<std::string>("a"), "xxxx");
    CHECK(!m.get<int>("a"));
}

TEST(Metadata, CopiesDoNotAliasData) {
    MetadataStore m{};
    m.set("x", std::vector<int>{1, 2});
    auto n{m};
    n.require<std::vector<int>>("x")[0] = 9;
    CHECK_EQ(m.require<std::vector<int>>("x")[0], 1);
}

TEST(Metadata, FrozenTableRejectsMutators) {
    MetadataStore m{};
    m.set("x", 1);
    m.freeze();
    CHECK(rejected([&] { m.set("x", 2); }, "frozen"));
    CHECK(rejected([&] { m.erase("x"); }, "frozen"));
    CHECK(rejected([&] { m.clear(); }, "frozen"));
    CHECK_EQ(m.require<int>("x"), 1);
}

TEST(Metadata, ErasingUnknownKeyIsHarmless) {
    MetadataStore m{};
    m.erase("x");
    CHECK(m.empty());
    m.set("x", 3);
    m.erase("x");
    CHECK(m.keys().empty());
}
