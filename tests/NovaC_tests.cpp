/// @file NovaC_tests.cpp
#include "support/Assertions.hpp"
#include <NovaC.hpp>

TEST(PublicAPI, InterpreterViaUmbrellaHeader) {
    auto vm = novac::language::Language(novac::language::standardLanguage()).interpreter();
    vm->run({"a","a.nc","int n=7;"});
    CHECK_EQ(vm->run({"b","b.nc","6*n;"}).asInt(),42);
}
TEST(PublicAPI, SourceAndVersionAreExposed) {
    novac::source::Source code{"test","demo.nc","return 4;"};
    auto base=novac::language::LanguageBuilder().add(novac::language::features::integerFeature()).build();
    CHECK_EQ(base.get("int").definition->name(),"int");
    CHECK(!code.text.empty() && !novac::Version.empty());
}
