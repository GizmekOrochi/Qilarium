/** @file Diagnostics.cpp
 *  @brief Report language diagnostics and ordinary exceptions through the selected stream.
 */
#include <cli/output/Diagnostics.hpp>

#include <qilarium/engine/foundation/Diagnostic.hpp>
#include <ostream>

namespace qilarium::cli {

void diagnose(std::ostream &out, const std::exception &error) {
    if (auto *e{dynamic_cast<const qilarium::diagnostics::DiagnosticException *>(&error)}) {
        qilarium::diagnostics::DiagnosticEngine diagnostics{};
        diagnostics.report(e->diagnostic());
        out << "Qilarium: " << diagnostics.format();
    } else {
        out << "Qilarium: " << error.what() << '\n';
    }
}

} // namespace qilarium::cli
