/** @file TracePrinter.cpp
 *  @brief Render version history and executed units separately from program output.
 */
#include <cli/output/TracePrinter.hpp>
#include <cli/output/Formatting.hpp>

#include <qilarium/language/interpretation/Interpreter.hpp>
#include <algorithm>
#include <map>
#include <ostream>
#include <vector>

namespace qilarium::cli {

void printHistory(std::ostream &out, const language::VersionHistory &versions) {
    out << "Language history\nV0  standard\n";
    for (language::VersionId i{1}; i < versions.size(); ++i) {
        auto &version{versions.get(i)};
        out << 'V' << i << " <-";
        for (auto parent : version.parents) {
            out << " V" << parent;
        }
        if (version.parents.size() > 1) {
            out << "  merge";
        } else if (version.delta.empty()) {
            out << "  fork";
        }
        for (auto &change : version.delta) {
            out << "  " << (change.replacement ? "+" : "-") << change.id;
        }
        out << '\n';
    }
}

void printTrace(std::ostream &out, const language::Interpreter &vm, const language::VersionHistory &versions) {
    printHistory(out, versions);
    auto &tree{vm.tree()};
    out << "Execution (" << tree.size() << " units)\n";
    std::map<const source::Source *, std::vector<std::size_t>> lines{};
    for (language::InterpretationId i{0}; i < tree.size(); ++i) {
        auto &record{tree.get(i)};
        auto &unit{record.unit};
        auto &starts{lines[unit.source.get()]};
        if (starts.empty()) {
            starts.push_back(0);
            auto &text{unit.source->text};
            for (std::size_t pos{}; pos < text.size(); ++pos) {
                if (text[pos] == '\n') {
                    starts.push_back(pos + 1);
                }
            }
        }
        auto line{std::upper_bound(starts.begin(), starts.end(), unit.begin) - starts.begin()};
        out << '#' << i;
        if (record.parent) {
            out << " parent=#" << *record.parent;
        }
        out << " V" << record.entryVersion << " -> V" << record.exitVersion << "  " << unit.source->name << ':' << line
            << ' '
            << escaped(std::string_view(unit.source->text)
                           .substr(unit.begin, std::min<std::size_t>(80, unit.end - unit.begin)))
            << (unit.end - unit.begin > 80 ? "..." : "") << '\n';
    }
    out << "Active V" << vm.version() << '\n';
}

} // namespace qilarium::cli
