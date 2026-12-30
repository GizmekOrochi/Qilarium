/**
 * @file MemoryOperations.cpp
 * @brief Implementation of MemoryOperations in the behavior module.
 *
 * @see qilarium/assets/memory/behavior/MemoryOperations.hpp
 */

#include "qilarium/assets/memory/behavior/MemoryOperations.hpp"

#include "qilarium/assets/memory/MemoryContext.hpp"
#include "qilarium/assets/memory/access/BitAccess.hpp"

namespace qilarium::assets::memory {

/**
 * @brief Executes the behavior handled by `execute`.
 *
 * @param context Value supplied for `context`.
 * @param request Value supplied for `request`.
 * @return Value produced by the operation.
 */
types::BitValue DirectLoadBitsHandler::execute(MemoryContext &context, const Request &request) const {
    return static_cast<const MemoryContext &>(context)
        .access(request.address.space)
        .loadBits(request.address.bitOffset, request.bitSize);
}

/**
 * @brief Executes the behavior handled by `execute`.
 *
 * @param context Value supplied for `context`.
 * @param request Value supplied for `request`.
 */
void DirectStoreBitsHandler::execute(MemoryContext &context, const Request &request) const {
    context.access(request.address.space).storeBits(request.address.bitOffset, request.value);
}

} // namespace qilarium::assets::memory
