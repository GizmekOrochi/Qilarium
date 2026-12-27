/// @file NativeHandleFeature_tests.cpp
#include "support/Programs.hpp"

TEST(NativeHandleFeature, ReferenceHandleReadsVariable) {
    programs::integer(R"(int x=3; Handle h=reflect(x); x=9; h.value;)", 9);
}

TEST(NativeHandleFeature, HandleWritesOriginal) {
    programs::integer(R"(int x=2; handle h=reflect(x); h.set("value",12); x;)", 12);
}

TEST(NativeHandleFeature, FeatureHandleReadsRoot) {
    programs::integer(R"(Feature f=V0::type::int; f.get("size");)", 4);
}

TEST(NativeHandleFeature, DanglingHandleRejected) {
    programs::rejects(R"(int a=0;handle ref=reflect(a);{int x=7;ref=reflect(x);} ref.value;)", "Dangling");
}
