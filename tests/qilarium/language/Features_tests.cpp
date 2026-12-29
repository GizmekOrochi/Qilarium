/// @file Features_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/language/Features.hpp>

#include <qilarium/language/Language.hpp>
#include <qilarium/language/versioning/DependencyGraph.hpp>

using namespace qilarium::language;

TEST(Features, EveryDependencyPrecedesItsConsumer) {
    auto all{standardLanguage()};
    auto order{DependencyGraph(all).order()};
    std::map<std::string, std::size_t> index{};
    for (auto &id : order) {
        CHECK(!index.contains(id));
        for (auto &dep : all.get(id).dependencies) {
            CHECK(index.contains(dep));
        }
        index.emplace(id, index.size());
    }
    CHECK_EQ(index.size(), all.features().size());
}

TEST(Features, FreshDescriptorsAreIndependent) {
    auto a{features::integerFeature()}, b{features::integerFeature()};
    CHECK(a.definition != b.definition);
    CHECK_EQ(a.definition->name(), b.definition->name());
}

TEST(Features, RemovedOperatorCannotParse) {
    auto features{standardLanguage().features()};
    features.erase("bitwise");
    Language lang{LanguageDefinition{std::move(features)}};
    auto vm{lang.interpreter()};
    CHECK_EQ(vm->run({"in", "in", "1+1;"}).asInt(), 2);
    CHECK(rejected([&] { vm->run({"in", "in", "1|2;"}); }));
}
