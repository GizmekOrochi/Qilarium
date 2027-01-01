/// @file TypeAliasFeature_tests.cpp
#include "support/Programs.hpp"

TEST(TypeAliasFeature, AliasOfAlias) {
    programs::integer(R"(typedef int Count; typedef Count Length; Length a=7; a;)", 7);
}

TEST(TypeAliasFeature, AliasUsesActiveWidth) {
    programs::integer(R"(typedef int Count; language.types.int.size=8; Count n=1; sizeof(n);)", 8);
}

TEST(TypeAliasFeature, AliasOfStruct) {
    programs::integer(R"(struct P{int x;};typedef P Pair;Pair p={6};p.x;)", 6);
}

TEST(TypeAliasFeature, RejectsUnknownTarget) {
    programs::rejects(R"(typedef Missing Count;)", "Unknown type");
}

TEST(TypeAliasFeature, RejectsNameCollision) {
    programs::rejects(R"(typedef int Count; typedef bool Count;)", "Duplicate type");
}

TEST(TypeAliasFeature, ReflectedPointerAliasesRetainThePointee) {
    programs::integer(R"(
        language.types.primitive("u3",3,1,"unsigned");
        language.types.add("Ptr","u3*");
        typedef u3 *Other;
        u3 x=1; Ptr p=&x; Other q=p; *q=6; x;
    )", 6);
}

TEST(TypeAliasFeature, SourceAliasAndReflectedAliasShareIdentity) {
    programs::integer(R"(
        typedef int Count;
        language.types.add("Length","Count");
        language.types.int.bits=16;
        Length value=23;
        sizeof(value);
    )", 2);
}
