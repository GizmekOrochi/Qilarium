/** @file ReplSession.cpp
 *  @brief Keep the interpreter alive between submissions and reset it on request.
 */
#include <cli/repl/ReplSession.hpp>
#include <cli/output/Formatting.hpp>
#include <cli/output/TracePrinter.hpp>

#include <ostream>
#include <utility>

namespace qilarium::cli {
namespace {

std::unique_ptr<language::Interpreter> makeInterpreter(language::Language &language, const Context &context) {
    auto vm = language.interpreter();
    vm->setInput(context.input);
    vm->setOutput(context.output);
    return vm;
}

} // namespace

ReplSession::ReplSession(const Context &context)
    : context_{context}, language_{language::standardLanguage()}, interpreter_{makeInterpreter(language_, context)} {}

bool ReplSession::command(std::string_view line) {
    if (line == ":quit" || line == ":q" || line == ":exit") {
        return false;
    }
    if (line == ":help") {
        context_.output << ":version  :history  :reset  :cancel  :quit\n";
    } else if (line == ":version") {
        context_.output << "V" << interpreter_->version() << '\n';
    } else if (line == ":history") {
        printHistory(context_.output, language_.history());
    } else if (line == ":reset") {
        language::Language fresh{language::standardLanguage()};
        interpreter_ = makeInterpreter(fresh, context_);
        language_ = std::move(fresh);
    } else {
        context_.error << "Unknown REPL command. Try :help\n";
    }
    return true;
}

void ReplSession::evaluate(std::string text) {
    display(context_.output, interpreter_->run({"<repl>", "<repl>", std::move(text)}));
}

} // namespace qilarium::cli
