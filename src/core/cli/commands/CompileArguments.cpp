/** @file CompileArguments.cpp
 *  @brief Validate the compile command line without opening files or spawning processes.
 */
#include <cli/commands/CompileArguments.hpp>

#include <utility>

namespace qilarium::cli {
namespace {

[[noreturn]] void usage() {
    throw UsageError(
        "usage: qilarium compile FILE [-o EXE] [--module FILE] [--clang PATH] [--include DIR --runtime LIB]");
}

} // namespace

CompileOptions parseCompileOptions(std::string_view executable, Arguments arguments) {
    if (arguments.empty()) {
        usage();
    }
    if (arguments.front() == "--") {
        arguments = arguments.subspan(1);
        if (arguments.empty()) {
            usage();
        }
    } else if (arguments.front().starts_with('-')) {
        usage();
    }

    CompileOptions options;
    options.executable = executable;
    options.input = arguments.front();
    arguments = arguments.subspan(1);
    bool driverSet = false;
    while (!arguments.empty()) {
        if (arguments.size() < 2 || arguments[1].empty()) {
            usage();
        }
        auto flag = arguments[0];
        std::filesystem::path value{arguments[1]};
        arguments = arguments.subspan(2);
        if (flag == "--module") {
            options.modules.push_back(std::move(value));
        } else if (flag == "-o" && options.output.empty()) {
            options.output = std::move(value);
        } else if (flag == "--clang" && !driverSet) {
            options.clang = std::move(value);
            driverSet = true;
        } else if (flag == "--include" && options.include.empty()) {
            options.include = std::move(value);
        } else if (flag == "--runtime" && options.runtime.empty()) {
            options.runtime = std::move(value);
        } else {
            usage();
        }
    }
    if (options.include.empty() != options.runtime.empty()) {
        usage();
    }
    return options;
}

} // namespace qilarium::cli
