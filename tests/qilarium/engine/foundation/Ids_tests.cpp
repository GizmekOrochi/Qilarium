#include "tester.hpp"
#include "qilarium/engine/foundation/Ids.hpp"

#include <string>

using qilarium::ids::ControlSignalKind;
using qilarium::ids::FieldName;
using qilarium::ids::NodeKind;
using qilarium::ids::Operation;
using qilarium::ids::ParseDomain;

TEST(NodeKind, StoresValue) {
    NodeKind kind{"IntegerLiteral"};

    CHECK(kind.value == "IntegerLiteral");
}

TEST(NodeKind, AllowsEmptyValue) {
    NodeKind kind{""};

    CHECK(kind.value.empty());
}

TEST(NodeKind, SupportsMovedString) {
    std::string value{"BinaryExpression"};

    NodeKind kind{std::move(value)};

    CHECK(kind.value == "BinaryExpression");
}

TEST(FieldName, StoresValue) {
    FieldName name{"value"};

    CHECK(name.value == "value");
}

TEST(FieldName, AllowsEmptyValue) {
    FieldName name{""};

    CHECK(name.value.empty());
}

TEST(ParseDomain, StoresValue) {
    ParseDomain domain{"expression"};

    CHECK(domain.value == "expression");
}

TEST(ParseDomain, AllowsEmptyValue) {
    ParseDomain domain{""};

    CHECK(domain.value.empty());
}

TEST(Operation, StoresValue) {
    Operation operation{"add"};

    CHECK(operation.value == "add");
}

TEST(Operation, AllowsEmptyValue) {
    Operation operation{""};

    CHECK(operation.value.empty());
}

TEST(ControlSignalKind, StoresValue) {
    ControlSignalKind signal{"language.break"};

    CHECK(signal.value == "language.break");
}

TEST(ControlSignalKind, AllowsEmptyValue) {
    ControlSignalKind signal{""};

    CHECK(signal.value.empty());
}
