/// @file MemoryContext_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/assets/memory/MemoryContext.hpp>

#include "support/Memory.hpp"

using namespace memory_tests;

namespace {

struct Probe {
    struct Request {
        const Fixture &fixture;
        AddressSpaceId id{};
    };

    using Result = bool;
};

struct InspectContext final : MemoryOperationHandler<Probe> {
    bool execute(MemoryContext &context, const Request &r) const override {
        const auto &c{context};
        return &c.types() == &r.fixture.types && &c.layouts() == &r.fixture.layouts &&
               &c.storage() == &r.fixture.storage && c.addressSpace(r.id).name == "ram" &&
               c.access(r.id).bitSize() == 64;
    }
};

} // namespace

TEST(MemoryContext, MutableOperationSeesOriginalServices) {
    Fixture f{};
    f.memory.capabilities().emplace<MemoryOperationHandler<Probe>, InspectContext>();
    CHECK(f.memory.invoke<Probe>(f.ram, {f, f.ram}));
}

TEST(MemoryContext, ConstOperationSeesReadOnlyBackend) {
    Fixture f{};
    f.memory.capabilities().emplace<MemoryOperationHandler<Probe>, InspectContext>();
    CHECK(std::as_const(f.memory).invoke<Probe>(f.ram, {f, f.ram}));
}

TEST(MemoryContext, MissingSpaceFailsInsideHandler) {
    Fixture f{};
    f.memory.capabilities().emplace<MemoryOperationHandler<Probe>, InspectContext>();
    CHECK(rejected<MemoryError>([&] { f.memory.invoke<Probe>(f.ram, {f, {88}}); }));
}
