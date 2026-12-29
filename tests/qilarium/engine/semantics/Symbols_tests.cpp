/// @file Symbols_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/engine/semantics/Symbols.hpp>
#include <Qilarium.hpp>

using namespace qilarium;
using namespace semantics;

TEST(ScopeGraph, RejectAbsentParent) {
    ScopeGraph graph{};
    CHECK(rejected([&] { graph.create(ScopeId{99}); }, "invalid parent"));
    CHECK(!graph.find(ScopeId{99}));
}

TEST(ScopeGraph, AncestorsAreNearestFirst) {
    ScopeGraph graph{};
    auto root{graph.create()}, parent{graph.create(root)}, child{graph.create(parent)};
    CHECK(graph.ancestors(child) == std::vector<ScopeId>({parent, root}));
    CHECK(graph.ancestors(child, true) == std::vector<ScopeId>({child, parent, root}));
    CHECK(!graph.parentOf(root));
}

TEST(ScopeGraph, IdentityUsesNodeAddress) {
    ScopeGraph graph{};
    auto a{ast::Node::make("same")}, b{ast::Node::make("same")};
    auto root{graph.create(std::nullopt, a.get())};
    graph.bind(*a, root);
    CHECK(graph.scopeOf(*a) == root);
    CHECK(!graph.scopeOf(*b));
    CHECK(graph.require(root).owner == a.get());
}

TEST(SymbolTable, LocalShadowsParentWithoutAffectingSiblings) {
    ScopeGraph g{};
    auto root{g.create()}, a{g.create(root)}, b{g.create(root)};
    SymbolTable symbols{g};
    auto global{symbols.declare("x", root)}, local{symbols.declare("x", a)};
    CHECK(symbols.resolveFirst("x", a) == local);
    CHECK(symbols.resolveFirst("x", b) == global);
    CHECK(symbols.lookupLocal("x", b).empty());
}

TEST(SymbolTable, OverloadsRemainOrdered) {
    ScopeGraph g{};
    auto root{g.create()};
    SymbolTable table{g};
    auto a{table.declare("f", root, "function")};
    auto b{table.declare("f", root, "function")};
    CHECK(table.resolve("f", root) == std::vector<SymbolId>({a, b}));
    CHECK(!table.resolveFirst("absent", root));
}

TEST(SymbolTable, RejectEmptyName) {
    ScopeGraph g{};
    SymbolTable table{g};
    auto root{g.create()};
    CHECK(rejected([&] { table.declare("", root); }, "empty"));
}

TEST(SymbolTable, StableReferencesSurviveGrowth) {
    ScopeGraph g{};
    auto root{g.create()};
    SymbolTable table{g};
    auto first{table.declare("key", root)};
    auto &record{table.mutableRecord(first)};
    record.metadata.set("slot", 42);
    for (int i{}; i < 1000; ++i) {
        table.declare(std::to_string(i), root);
    }
    CHECK_EQ(table.require(first).metadata.require<int>("slot"), 42);
    CHECK(&record == table.find(first));
}
