#include <internal/qilarium/language/interpretation/SourceRanges.hpp>
#include "tester.hpp"

TEST(SourceRanges, KeywordRequiresIdentifierBoundary) {
    using qilarium::language::detail::starts;
    CHECK(starts("if(x)", "if"));
    CHECK(!starts("if_true", "if"));
}
