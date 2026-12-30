/**
 * @file InterpretationUnit.hpp
 * @brief Retains unparsed source ranges for contextual interpretation.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_INTERPRETATIONUNIT_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_INTERPRETATIONUNIT_HPP

#include <qilarium/engine/source/Source.hpp>
#include <memory>

namespace qilarium::language {

/**
 * @struct InterpretationUnit
 * @brief Retains unparsed source ranges for contextual interpretation.
 */
struct InterpretationUnit {
    std::shared_ptr<const source::Source> source{}; /**< Shared ownership keeps a saved function body readable. */
    std::size_t begin{}; /**< First byte in the original source. */
    std::size_t end{}; /**< Exclusive upper byte offset, at most the source length. */
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_INTERPRETATION_INTERPRETATIONUNIT_HPP
