/// @file StringFeature_tests.cpp
#include "support/Programs.hpp"

TEST(StringFeature, EmptyDefault) {
    programs::integer(R"(string s; len(s);)", 0);
}

TEST(StringFeature, Concatenation) {
    programs::text(R"(string a="Qila"; a+="rium"; a;)", "Qilarium");
}

TEST(StringFeature, LexicalOrder) {
    programs::boolean(R"("abc"<"abd";)", true);
}

TEST(StringFeature, CopyIsIndependent) {
    programs::text(R"(string a="a"; string b=a; b+="b"; a;)", "a");
}

TEST(StringFeature, WrongTypeRejected) {
    programs::rejects(R"(string s=1;)", "Cannot convert");
}
