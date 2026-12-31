/** @file ReplSession.hpp
 *  @brief Session state shared by successive interactive submissions.
 */
#pragma once

#include <cli/routing/Command.hpp>
#include <qilarium/language/Language.hpp>
#include <memory>
#include <string>

namespace qilarium::cli {

class ReplSession {
public:
    explicit ReplSession(const Context &context);

    /** Return false when the user has asked to leave the session. */
    bool command(std::string_view line);

    /** Execute a complete submission. The caller handles recovery and input buffering. */
    void evaluate(std::string text);

private:
    Context context_;
    language::Language language_;
    std::unique_ptr<language::Interpreter> interpreter_;
};

} // namespace qilarium::cli
