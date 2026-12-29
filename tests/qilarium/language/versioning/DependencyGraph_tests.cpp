/// @file DependencyGraph_tests.cpp
#include "support/Language.hpp"

using namespace language_tests;

TEST(LanguageDefinition, TopologyAndDiamondInvalidation) {
    LanguageBuilder b{};
    b.add(feature("d", {"b", "c"})).add(feature("c", {"a"})).add(feature("b", {"a"})).add(feature("a"));
    DependencyGraph graph{b.build()};
    CHECK(graph.order() == std::vector<std::string>({"a", "b", "c", "d"}));
    CHECK(graph.affected("b") == std::vector<std::string>({"b", "d"}));
    CHECK(graph.affected("a") == graph.order());
    CHECK(throws([&] { graph.affected("z"); }));
}

TEST(LanguageDefinition, RejectDependencyCycle) {
    CHECK(throws([] { LanguageBuilder().add(feature("a", {"b"})).add(feature("b", {"a"})).build(); }, "cycle"));
}
