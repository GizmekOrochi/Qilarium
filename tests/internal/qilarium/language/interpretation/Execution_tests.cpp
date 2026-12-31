#include <internal/qilarium/language/interpretation/Execution.hpp>
#include "tester.hpp"

TEST(Execution, CopyDetachesAssignmentTarget) {
    using namespace qilarium::language::detail;
    auto cell = std::make_shared<Cell>();
    Datum value;
    value.place = cell;
    CHECK(value.copy().place.expired());
    CHECK(!value.place.expired());
}
