/// @file Handlers_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/engine/execution/Handlers.hpp>
#include <Qilarium.hpp>

using namespace qilarium;

TEST(Handlers, ExpressionsObserveSharedEnvironment) {
    runtime::RuntimeRegistry registry{};
    runtime::RuntimeContext ctx{registry};
    ctx.env().define("x", runtime::Value::integer(9));
    runtime::ExprHandler load{[](const ast::Node &, runtime::RuntimeContext &c) { return *c.env().resolve("x"); }};
    registry.expression("Read", load);
    auto node{ast::Node::make("Read")};
    CHECK_EQ(ctx.eval(*node).asInt(), 9);
    ctx.env().assign("x", runtime::Value::integer(10));
    CHECK_EQ(ctx.eval(*node).asInt(), 10);
}

TEST(Handlers, DeclarationRetainsSharedNode) {
    runtime::RuntimeRegistry registry{};
    runtime::RuntimeContext ctx{registry};
    runtime::DeclHandler decl{[](const ast::NodePtr &n, runtime::RuntimeContext &c) { c.bindNode("key", n); }};
    registry.declaration("Decl", decl);
    registry.declare(ast::Node::make("Decl"), ctx);
    CHECK_EQ(ctx.boundNode("key")->kind(), "Decl");
}

TEST(Handlers, StatementCanTransferControl) {
    runtime::RuntimeRegistry registry{};
    runtime::RuntimeContext ctx{registry};
    registry.statement(
        "Done", [](const ast::Node &, runtime::RuntimeContext &c) { c.returnValue(runtime::Value::integer(5)); });
    ctx.exec(*ast::Node::make("Done"));
    CHECK_EQ(ctx.takeReturn().asInt(), 5);
    CHECK(!ctx.hasSignal());
}
