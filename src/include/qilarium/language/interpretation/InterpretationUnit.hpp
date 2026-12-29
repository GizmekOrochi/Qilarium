/// @file InterpretationUnit.hpp
/// @brief Retains unparsed source ranges for contextual interpretation.
#pragma once

#include <qilarium/engine/source/Source.hpp>
#include <memory>

namespace qilarium::language {

/// Retains unparsed source ranges for contextual interpretation.
struct InterpretationUnit {
    std::shared_ptr<const source::Source> source{};
    std::size_t begin{};
    std::size_t end{};
};

} // namespace qilarium::language
