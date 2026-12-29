/// @file MemoryOperations_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/assets/memory/behavior/MemoryOperations.hpp>

#include "support/Memory.hpp"

using namespace memory_tests;

TEST(MemoryOperations, MissingHandlerIsExplicit) {
    struct Custom {
        struct Request {};

        using Result = void;
    };

    Fixture f{};
    CHECK(rejected<MemoryError>([&] { f.memory.invoke<Custom>(f.ram, {}); }, "no handler"));
}

TEST(MemoryOperations, MutableStoreAndConstLoad) {
    Fixture f{};
    f.memory.invoke<StoreBitsOperation>(f.ram, {{f.ram, 57}, BitValue::fromUnsigned(95, 7)});
    auto v{std::as_const(f.memory).invoke<LoadBitsOperation>(f.ram, {{f.ram, 57}, 7})};
    CHECK_EQ(v.toUnsigned(), 95u);
}

TEST(MemoryOperations, ConstOperationCannotWrite) {
    Fixture f{};
    CHECK(
        rejected<MemoryError>(
            [&] {
                std::as_const(f.memory).invoke<StoreBitsOperation>(f.ram, {{f.ram, 0}, BitValue::fromUnsigned(1, 1)});
            },
            "mutable access"));
    CHECK_EQ(f.memory.invoke<LoadBitsOperation>(f.ram, {{f.ram, 0}, 1}).toUnsigned(), 0u);
}

TEST(MemoryOperations, BackendBoundsAreEnforced) {
    Fixture f{};
    CHECK(rejected([&] { f.memory.invoke<LoadBitsOperation>(f.ram, {{f.ram, 63}, 2}); }));
    CHECK(rejected([&] { f.memory.invoke<StoreBitsOperation>(f.ram, {{f.ram, 64}, BitValue(1)}); }));
}
