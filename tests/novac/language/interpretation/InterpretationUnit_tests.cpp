/// @file InterpretationUnit_tests.cpp
#include "support/Assertions.hpp"
#include <novac/language/interpretation/InterpretationUnit.hpp>

#include <novac/language/interpretation/StructuralParser.hpp>
using namespace novac::language;
namespace {
InterpretationUnit excerpt() {
    return {std::make_shared<const novac::source::Source>("a","a.nc","other; /*x*/ y; trailing;"),6,15};
}
}
TEST(InterpretationUnit, OffsetsAreAbsoluteBytes) {
    auto u=StructuralParser{}.next(excerpt());
    CHECK(u.has_value());
    CHECK_EQ(u->begin,13u);
    CHECK_EQ(u->end,15u);
    CHECK_EQ(u->source->text.substr(u->begin,u->end-u->begin),"y;");
}
TEST(InterpretationUnit, EmptySliceIsEndOfInput) {
    auto input=excerpt();input.end=input.begin;
    CHECK(!StructuralParser{}.next(input));
}
TEST(InterpretationUnit, ReversedOffsetsRejected) {
    auto input=excerpt();input.end=3;
    CHECK(rejected<std::invalid_argument>([&]{StructuralParser{}.next(input);}));
}
TEST(InterpretationUnit, OutOfBoundsRejected) {
    auto input=excerpt();input.end=input.source->text.size()+1;
    CHECK(rejected<std::invalid_argument>([&]{StructuralParser{}.next(input);}));
}
TEST(InterpretationUnit, IncompleteSubrangeCannotConsumeNextUnit) {
    auto input=excerpt();input.end=14;
    CHECK(rejected([&]{StructuralParser{}.next(input);},"terminator"));
}
