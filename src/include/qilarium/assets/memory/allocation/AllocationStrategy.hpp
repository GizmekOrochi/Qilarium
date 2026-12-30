/**
 * @file AllocationStrategy.hpp
 * @brief Destroys the `AllocationStrategy` instance.
 *
 * Declares AllocationRequest, AllocationPlacement, AllocationStrategy, LinearAllocationStrategy.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_ALLOCATION_ALLOCATIONSTRATEGY_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_ALLOCATION_ALLOCATIONSTRATEGY_HPP

#include "qilarium/assets/memory/model/Memory.hpp"

#include <cstddef>
#include <optional>
#include <span>

namespace qilarium::assets::memory {

struct AllocationRequest {
    AddressRange region{};
    std::size_t bitSize{};
    std::size_t alignmentBits{1};
};

struct AllocationPlacement {
    std::size_t regionRelativeBitOffset{};
};

class AllocationStrategy {
public:
    /**
     * @brief Destroys the `AllocationStrategy` instance.
     */
    virtual ~AllocationStrategy() = default;

    /**
     * @brief Propose a placement that respects the request and existing allocations.
     *
     * @param request Arguments specific to the requested operation.
     * @param existing Allocations already considered occupied by the strategy.
     * @return Candidate location, or an empty optional if no placement is available.
     */
    virtual std::optional<AllocationPlacement>
    place(const AllocationRequest &request, std::span<const Allocation> existing) = 0;
};

/**
 * @class LinearAllocationStrategy
 * @brief Default first-fit strategy using active allocations as occupied ranges.
 */
class LinearAllocationStrategy final : public AllocationStrategy {
public:
    /**
     * @brief Propose a placement that respects the request and existing allocations.
     *
     * @param request Arguments specific to the requested operation.
     * @param existing Allocations already considered occupied by the strategy.
     * @return Candidate location, or an empty optional if no placement is available.
     */
    std::optional<AllocationPlacement>
    place(const AllocationRequest &request, std::span<const Allocation> existing) override;

private:
    /**
     * @brief Round an offset up to the nearest permitted alignment.
     *
     * @param value Value to store or convert.
     * @param alignment Required spacing between valid starting offsets.
     * @return Smallest aligned offset greater than or equal to the input.
     */
    static std::size_t alignUp(std::size_t value, std::size_t alignment);

    /**
     * @brief Check whether the requested extent fits before the exclusive end.
     *
     * @param begin First position in the candidate range.
     * @param size Extent of the candidate range.
     * @param end Exclusive upper bound of the range.
     * @return True if the complete interval lies within the specified bound.
     */
    static bool fits(std::size_t begin, std::size_t size, std::size_t end) noexcept;
};

} // namespace qilarium::assets::memory

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_ALLOCATION_ALLOCATIONSTRATEGY_HPP
