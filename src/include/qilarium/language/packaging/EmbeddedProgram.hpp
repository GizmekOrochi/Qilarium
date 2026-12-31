/**
 * @file EmbeddedProgram.hpp
 * @brief Execute a self-contained bundle of Qilarium sources without filesystem imports.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_PACKAGING_EMBEDDEDPROGRAM_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_PACKAGING_EMBEDDEDPROGRAM_HPP

#include <qilarium/engine/execution/Value.hpp>
#include <iosfwd>
#include <string>
#include <vector>

namespace qilarium::language {

struct EmbeddedSource {
    std::string path{}; /**< Portable path relative to the bundle root. */
    std::string text{}; /**< Original source bytes. */
};

/**
 * @brief Owns an entry point and explicitly bundled modules. Each run creates a fresh
 * interpreter, retaining all runtime syntax and language revision capabilities.
 */
class EmbeddedProgram {
public:
    EmbeddedProgram(EmbeddedSource entry, std::vector<EmbeddedSource> modules = {});

    /** @brief Run with a fresh program state and a bundle-only import resolver. */
    runtime::Value run(std::istream &input, std::ostream &output) const;

private:
    EmbeddedSource entry_{};
    std::vector<EmbeddedSource> modules_{};
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_PACKAGING_EMBEDDEDPROGRAM_HPP
