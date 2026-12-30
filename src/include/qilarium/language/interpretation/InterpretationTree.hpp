/**
 * @file InterpretationTree.hpp
 * @brief Records execution branches separately from language revision history.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_INTERPRETATIONTREE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_INTERPRETATIONTREE_HPP

#include <map>

#include "InterpretationUnit.hpp"
#include "../versioning/LanguageVersion.hpp"

namespace qilarium::language {

/**
 * @brief Records execution branches separately from language revision history.
 */
using InterpretationId = std::uint64_t;

/**
 * @struct InterpretationRecord
 * @brief One execution of a source range with its entry and exit revisions.
 */
struct InterpretationRecord {
    InterpretationId id{}; /**< Sequence number assigned when entering the unit. */
    std::optional<InterpretationId> parent{}; /**< Enclosing record, or an empty optional for a top-level unit. */
    VersionId entryVersion{}; /**< Pinned rules used when entering the range. */
    VersionId exitVersion{}; /**< Active language on leaving the unit, including during unwinding. */
    InterpretationUnit unit{}; /**< Original source and byte interval of this visit. */
};

/**
 * @class InterpretationTree
 * @brief Retains visits in entry order, including repeated visits to loop bodies.
 */
class InterpretationTree {
public:
    /**
     * @brief Open a record under an existing parent or at the root.
     *
     * @param[in] parent Enclosing visit, or an empty optional for a top-level unit.
     * @param[in] version Language pinned for this visit.
     * @param[in] unit Valid range in a retained source.
     * @return Fresh ID, starting at zero for the first visit.
     * @throws std::out_of_range If the parent does not exist.
     */
    InterpretationId enter(std::optional<InterpretationId> parent, VersionId version, InterpretationUnit unit);

    /**
     * @brief Record the revision selected upon exiting a unit.
     *
     * @param[in] id Identifier returned by enter().
     * @param[in] version Active successor revision.
     * @throws std::out_of_range If the visit is unknown.
     */
    void leave(InterpretationId id, VersionId version);

    /**
     * @brief Inspect a retained source range and its entry and exit revisions.
     *
     * @param[in] id Visit identifier in this tree.
     * @return Record owned by the tree.
     * @throws std::out_of_range If the visit is unknown.
     */
    const InterpretationRecord &get(InterpretationId id) const;

    /** @brief Count recorded visits, including nested units. */
    std::size_t size() const noexcept {
        return records_.size();
    }

private:
    std::map<InterpretationId, InterpretationRecord> records_{};
    InterpretationId next_{};
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_INTERPRETATIONTREE_HPP
