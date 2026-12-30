/**
 * @file main.cpp
 * @brief Qilarium's command line. All UI, option handling and process status live here.
 */
#include <Qilarium.hpp>
#include <qilarium/language/interpretation/Inspection.hpp>
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <sstream>
#include <string_view>

namespace {
namespace fs = std::filesystem;
using namespace qilarium::language;
using qilarium::source::Source;
using View = std::string_view;

enum class Mode { Run, Eval, Check, Tokens, Ast, Trace, Repl, Version, Help };

struct Command {
    Mode mode{};
    View name{}, alias{}, operand{}, description{};
};

/**
 * @brief One table drives help, aliases and arity validation.
 */
constexpr Command commands[]{
    {Mode::Run, "run", "--language", "FILE", "Execute Qilarium (also the default for a file)"},
    {Mode::Eval, "eval", "--eval", "CODE", "Evaluate inline code and display its result (-e)"},
    {Mode::Check, "check", "", "FILE", "Check static syntax without running the program"},
    {Mode::Tokens, "tokens", "", "FILE", "List V0 tokens with line and column"},
    {Mode::Ast, "ast", "", "FILE", "Show the static syntax tree and deferred regions"},
    {Mode::Trace, "trace", "", "FILE", "Execute and trace units and language revisions to stderr"},
    {Mode::Repl, "repl", "", "", "Open an interactive session"},
    {Mode::Version, "--version", "-v", "", "Print the project version"},
    {Mode::Help, "--help", "-h", "", "Show this help"},
};

void help(std::ostream &out) {
    out << "Qilarium " << qilarium::Version << "\n\nUsage: qilarium FILE | qilarium COMMAND [ARG]\n\n";
    for (auto &command : commands) {
        std::string usage{command.name};
        if (!command.alias.empty()) {
            usage += ", " + std::string(command.alias);
        }
        if (!command.operand.empty()) {
            usage += " " + std::string(command.operand);
        }
        out << "  " << std::left << std::setw(26) << usage << command.description << '\n';
    }
    out << "\nUse - for stdin or -- FILE for a filename starting with a dash.\n"
           "Exit codes: 0 success, 1 input or language error, 2 usage, 3 incomplete check.\n"
           "Examples:\n  qilarium main.qlm\n  qilarium -e '6 * 7'\n  qilarium trace main.qlm\n";
}

struct UsageError : std::invalid_argument {
    using std::invalid_argument::invalid_argument;
};

struct Invocation {
    Mode mode{};
    std::string argument{};
};

Invocation parse(int count, char **args) {
    if (count == 1) {
        return {Mode::Help};
    }
    View name{args[1]};
    if (name == "help") {
        name = "--help";
    }
    if (name == "-e") {
        name = "eval";
    }
    if (name == "--" && count == 3) {
        return {Mode::Run, args[2]};
    }
    for (auto &command : commands) {
        if (name != command.name && (command.alias.empty() || name != command.alias)) {
            continue;
        }
        int offset{count >= 3 && View(args[2]) == "--" && !command.operand.empty() ? 3 : 2};
        if (count != offset + static_cast<int>(!command.operand.empty())) {
            throw UsageError("usage: qilarium " + std::string(command.name) + " " + std::string(command.operand));
        }
        return {command.mode, command.operand.empty() ? "" : args[offset]};
    }
    if (name.starts_with('-') && name != "-") {
        throw UsageError("unknown option " + std::string(name));
    }
    if (count != 2 || name.empty()) {
        throw UsageError("expected one file or a command");
    }
    return {Mode::Run, args[1]};
}

Source readFile(const fs::path &path) {
    if (!fs::is_regular_file(path)) {
        throw std::runtime_error("cannot open file " + path.string());
    }
    std::ifstream in{path, std::ios::binary};
    if (!in) {
        throw std::runtime_error("cannot read file " + path.string());
    }
    std::string text{std::istreambuf_iterator<char>(in), {}};
    if (in.bad()) {
        throw std::runtime_error("read failed for " + path.string());
    }
    return {fs::canonical(path).string(), path.string(), std::move(text)};
}

Source readSource(const std::string &path) {
    if (path != "-") {
        return readFile(path);
    }
    return {"<stdin>", "<stdin>", std::string(std::istreambuf_iterator<char>(std::cin), {})};
}

/**
 * @brief Only file execution gets an import resolver. Resolve symlinks before the root check.
 */
LanguageDefinition withImports(const Source &entry) {
    if (entry.id.starts_with('<')) {
        return standardLanguage();
    }
    auto root{fs::path(entry.id).parent_path()};
    auto files{std::make_shared<qilarium::controllers::EngineFeature>("cli.modules")};
    files->onInstall([root](qilarium::controllers::EngineController &engine) {
        engine.sources().resolver("local", [root](const qilarium::source::SourceRequest &request) {
            auto from{fs::path(request.importer).parent_path()};
            auto file{fs::canonical((from.empty() ? root : from) / request.specifier)};
            auto relative{file.lexically_relative(root)};
            if (relative.empty() || *relative.begin() == "..") {
                throw std::runtime_error("import outside program directory");
            }
            return readFile(file);
        });
    });
    auto features{standardLanguage().features()};
    features.emplace(files->name(), Feature{files, {}, {}});
    return LanguageDefinition(std::move(features));
}

std::string escaped(View text) {
    std::ostringstream result{};
    result << '"';
    for (unsigned char ch : text) {
        switch (ch) {
        case '\n':
            result << "\\n";
            break;
        case '\r':
            result << "\\r";
            break;
        case '\t':
            result << "\\t";
            break;
        case '"':
        case '\\':
            result << '\\' << ch;
            break;
        default:
            if (ch < 32 || ch == 127) {
                result << "\\x" << std::hex << std::setw(2) << std::setfill('0') << unsigned(ch);
            } else {
                result << ch;
            }
        }
    }
    return result.str() + '"';
}

void dumpTokens(const Source &source, const PreparedLanguage &rules) {
    static constexpr std::array names{"Identifier", "Keyword", "Symbol", "Integer", "Float", "String", "End", "Custom"};
    auto tokens{rules.rules().engine().tokenizeSource(source)};
    for (auto &token : tokens) {
        auto kind{token.tag.empty() ? names.at(static_cast<std::size_t>(token.kind)) : token.tag};
        std::cout << token.line << ':' << token.column << "  " << kind << "  "
                  << escaped(token.rawText.empty() ? token.text : token.rawText) << '\n';
    }
}

void dumpTree(const SyntaxNode &node, unsigned depth = 0) {
    std::cout << std::string(depth * 2, ' ') << node.kind;
    if (!node.value.empty()) {
        std::cout << ' ' << escaped(node.value);
    }
    std::cout << '\n';
    for (auto &child : node.children) {
        dumpTree(child, depth + 1);
    }
}

int analyze(Mode mode, const Source &source) {
    VersionHistory history{standardLanguage()};
    auto rules{history.prepare(history.root())};
    if (mode == Mode::Tokens) {
        dumpTokens(source, *rules);
        return 0;
    }
    auto report{inspect(source, *rules)};
    if (mode == Mode::Ast) {
        dumpTree(report.root);
    }
    if (report.deferred) {
        std::cerr << source.name << ": partial V0 analysis, " << report.deferred
                  << " region(s) require runtime syntax\n";
        return mode == Mode::Check ? 3 : 0;
    }
    if (mode == Mode::Check) {
        std::cout << source.name << ": syntax OK (V0)\n";
    }
    return 0;
}

/**
 * @brief Revisions and executed units are separate graphs. Keep both off the program's stdout.
 */
void history(std::ostream &out, const VersionHistory &versions) {
    out << "Language history\nV0  standard\n";
    for (VersionId i{1}; i < versions.size(); ++i) {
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

void trace(const Interpreter &vm, const VersionHistory &versions) {
    history(std::cerr, versions);
    auto &tree{vm.tree()};
    std::cerr << "Execution (" << tree.size() << " units)\n";
    std::map<const Source *, std::vector<std::size_t>> lines{};
    for (InterpretationId i{0}; i < tree.size(); ++i) {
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
        std::cerr << '#' << i;
        if (record.parent) {
            std::cerr << " parent=#" << *record.parent;
        }
        std::cerr << " V" << record.entryVersion << " -> V" << record.exitVersion << "  " << unit.source->name << ':'
                  << line << ' '
                  << escaped(
                         View(unit.source->text).substr(unit.begin, std::min<std::size_t>(80, unit.end - unit.begin)))
                  << (unit.end - unit.begin > 80 ? "..." : "") << '\n';
    }
    std::cerr << "Active V" << vm.version() << '\n';
}

void display(const qilarium::runtime::Value &value) {
    if (!std::holds_alternative<std::monostate>(value.data())) {
        std::cout << value.toString() << '\n';
    }
}

void diagnose(const std::exception &error) {
    if (auto *e{dynamic_cast<const qilarium::diagnostics::DiagnosticException *>(&error)}) {
        qilarium::diagnostics::DiagnosticEngine diagnostics{};
        diagnostics.report(e->diagnostic());
        std::cerr << "Qilarium: " << diagnostics.format();
    } else {
        std::cerr << "Qilarium: " << error.what() << '\n';
    }
}

/**
 * @brief A failed evaluation discards its pending text and leaves the session alive.
 */
int repl() {
    Language language{standardLanguage()};
    auto vm{language.interpreter()};
    std::string buffer{}, line{};
    std::cout << "Qilarium " << qilarium::Version << "  (:help for commands)\n";
    while (true) {
        std::cout << (buffer.empty() ? "nc> " : "... ") << std::flush;
        if (!std::getline(std::cin, line)) {
            if (buffer.empty()) {
                return 0;
            }
            std::cerr << "Qilarium: incomplete input\n";
            return 1;
        }
        if (line == ":cancel") {
            buffer.clear();
            continue;
        }
        if (buffer.empty() && line.starts_with(':')) {
            if (line == ":quit" || line == ":q" || line == ":exit") {
                break;
            }
            if (line == ":help") {
                std::cout << ":version  :history  :reset  :cancel  :quit\n";
            } else if (line == ":version") {
                std::cout << "V" << vm->version() << '\n';
            } else if (line == ":history") {
                history(std::cout, language.history());
            } else if (line == ":reset") {
                vm.reset();
                language = Language(standardLanguage());
                vm = language.interpreter();
            } else {
                std::cerr << "Unknown REPL command. Try :help\n";
            }
            continue;
        }
        if (buffer.empty() && line.find_first_not_of(" \t\r") == std::string::npos) {
            continue;
        }
        buffer += line + '\n';
        try {
            auto state{inputState(buffer)};
            if (state == InputState::Incomplete) {
                continue;
            }
            if (state == InputState::NeedsTerminator) {
                buffer += ';';
            }
            display(vm->run({"<repl>", "<repl>", buffer}));
        } catch (const std::exception &e) {
            diagnose(e);
        }
        buffer.clear();
    }
    return 0;
}

int dispatch(Invocation request) {
    auto &[mode, arg]{request};
    switch (mode) {
    case Mode::Help:
        help(std::cout);
        return 0;
    case Mode::Version:
        std::cout << "Qilarium " << qilarium::Version << '\n';
        return 0;
    case Mode::Repl:
        return repl();
    case Mode::Check:
    case Mode::Tokens:
    case Mode::Ast:
        return analyze(mode, readSource(arg));
    case Mode::Run:
    case Mode::Eval:
    case Mode::Trace:
        break;
    }
    if (mode == Mode::Eval && inputState(arg) == InputState::NeedsTerminator) {
        arg += "\n;";
    }
    auto source{mode == Mode::Eval ? Source{"<eval>", "<eval>", arg} : readSource(arg)};
    Language language{withImports(source)};
    auto vm{language.interpreter()};
    try {
        auto result{vm->run(source)};
        if (mode == Mode::Eval) {
            display(result);
        }
    } catch (...) {
        if (mode == Mode::Trace) {
            trace(*vm, language.history());
        }
        throw;
    }
    if (mode == Mode::Trace) {
        trace(*vm, language.history());
    }
    return 0;
}

} // namespace

int main(int argc, char **argv) {
    try {
        return dispatch(parse(argc, argv));
    } catch (const UsageError &error) {
        std::cerr << "Qilarium: " << error.what() << "\nTry 'qilarium --help'.\n";
        return 2;
    } catch (const std::exception &error) {
        diagnose(error);
        return 1;
    }
}
