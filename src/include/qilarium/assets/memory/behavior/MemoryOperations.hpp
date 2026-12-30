/**
 * @file MemoryOperations.hpp
 * @brief Standard raw-load operation. Custom handlers may override it per scope.
 *
 * Declares LoadBitsOperation, StoreBitsOperation, DirectLoadBitsHandler, DirectStoreBitsHandler.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_BEHAVIOR_MEMORYOPERATIONS_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_BEHAVIOR_MEMORYOPERATIONS_HPP

#include "qilarium/assets/memory/behavior/MemoryCapabilities.hpp"
#include "qilarium/assets/memory/model/Memory.hpp"
#include "qilarium/assets/types/model/Storage.hpp"

#include <cstddef>

namespace qilarium::assets::memory {

/**
 * @struct LoadBitsOperation
 * @brief Standard raw-load operation. Custom handlers may override it per scope.
 */
struct LoadBitsOperation {
    struct Request {
        Address address{};
        std::size_t bitSize{};
    };

    using Result = types::BitValue;
};

/**
 * @struct StoreBitsOperation
 * @brief Standard raw-store operation. Custom handlers may override it per scope.
 */
struct StoreBitsOperation {
    struct Request {
        Address address{};
        types::BitValue value{};
    };

    using Result = void;
};

/**
 * @class DirectLoadBitsHandler
 * @brief Default raw-load implementation delegating to the address-space BitAccess.
 */
class DirectLoadBitsHandler final : public MemoryOperationHandler<LoadBitsOperation> {
public:
    /**
     * @brief Execute the requested memory operation in the supplied context.
     *
     * @param context Active context for the operation and its nested requests.
     * @param request Arguments specific to the requested operation.
     */
    types::BitValue execute(MemoryContext &context, const Request &request) const override;
};

/**
 * @class DirectStoreBitsHandler
 * @brief Default raw-store implementation delegating to the address-space BitAccess.
 */
class DirectStoreBitsHandler final : public MemoryOperationHandler<StoreBitsOperation> {
public:
    /**
     * @brief Execute the requested memory operation in the supplied context.
     *
     * @param context Active context for the operation and its nested requests.
     * @param request Arguments specific to the requested operation.
     */
    void execute(MemoryContext &context, const Request &request) const override;
};

} // namespace qilarium::assets::memory

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_BEHAVIOR_MEMORYOPERATIONS_HPP
