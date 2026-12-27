// Records execution branches separately from language revision history.
#pragma once
#include <map>
#include "InterpretationUnit.hpp"
#include "../versioning/LanguageVersion.hpp"

namespace novac::language {
/// Records execution branches separately from language revision history.
using InterpretationId = std::uint64_t;
struct InterpretationRecord {
    InterpretationId id;
    std::optional<InterpretationId> parent;
    VersionId entryVersion;
    VersionId exitVersion;
    InterpretationUnit unit;
};
class InterpretationTree {
public:
    InterpretationId enter(std::optional<InterpretationId> parent, VersionId version, InterpretationUnit unit);
    void leave(InterpretationId id, VersionId version);
    const InterpretationRecord& get(InterpretationId id) const;
private:
    std::map<InterpretationId, InterpretationRecord> records_;
    InterpretationId next_{};
};
} // namespace novac::language
