/// @file Qilarium_tests.cpp
#include "support/Assertions.hpp"

#include <Qilarium.hpp>

TEST(PublicAPI, InterpreterViaUmbrellaHeader) {
    auto vm{qilarium::language::Language(qilarium::language::standardLanguage()).interpreter()};
    vm->run({"a", "a.qlm", "int n=7;"});
    CHECK_EQ(vm->run({"b", "b.qlm", "6*n;"}).asInt(), 42);
}

TEST(PublicAPI, SourceAndVersionAreExposed) {
    qilarium::source::Source code{"test", "demo.qlm", "return 4;"};
    auto base{qilarium::language::LanguageBuilder().add(qilarium::language::features::integerFeature()).build()};
    CHECK_EQ(base.get("int").definition->name(), "int");
    CHECK(!code.text.empty() && !qilarium::Version.empty());
}
