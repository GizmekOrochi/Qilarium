#include <internal/qilarium/language/features/Contributions.hpp>
#include "tester.hpp"

TEST(Contributions, ConfigRetainsTypedOptions) {
    using namespace qilarium::language::detail;
    Config config{"example", {{"priority", 17}}};
    CHECK_EQ(option<int>(config, "priority"), 17);
}
