/// @file InterpretationTree.hpp
/// @brief Records execution branches separately from language revision history.
#pragma once

#include <map>

#include "InterpretationUnit.hpp"
#include "../versioning/LanguageVersion.hpp"

namespace qilarium::language {

/// Records execution branches separately from language revision history.
using InterpretationId = std::uint64_t;

struct InterpretationRecord {
    InterpretationId id{};
    std::optional<InterpretationId> parent{};
    VersionId entryVersion{};
    VersionId exitVersion{};
    InterpretationUnit unit{};
};

class InterpretationTree {
public:
    /// Open a record under an existing parent or at the root.
    InterpretationId enter(std::optional<InterpretationId> parent, VersionId version, InterpretationUnit unit);

    /// Record the revision selected upon exiting a unit.
    void leave(InterpretationId id, VersionId version);

    /// Inspect a retained source range and its entry and exit revisions.
    const InterpretationRecord &get(InterpretationId id) const;

    std::size_t size() const noexcept {
        return records_.size();
    }

private:
    std::map<InterpretationId, InterpretationRecord> records_{};
    InterpretationId next_{};
};

} // namespace qilarium::language
