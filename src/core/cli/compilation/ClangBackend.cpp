/** @file ClangBackend.cpp
 *  @brief Select toolchain flags and verify that the native link produced an executable.
 */
#include <cli/compilation/ClangBackend.hpp>
#include <cli/platform/Process.hpp>

#include <stdexcept>
#include <system_error>
#include <utility>
#include <vector>

namespace qilarium::cli {
namespace fs = std::filesystem;

ClangBackend::ClangBackend(fs::path driver) : driver_{std::move(driver)} {
    if (driver_.empty()) {
        throw std::invalid_argument("Missing Clang driver");
    }
}

void ClangBackend::build(const fs::path &source, const fs::path &output, const RuntimeSdk &sdk) const {
    std::vector<fs::path> arguments{"-std=c++20",
                                    "-O2",
                                    "-I",
                                    fs::absolute(sdk.include),
                                    fs::absolute(source),
                                    fs::absolute(sdk.library),
                                    "-o",
                                    fs::absolute(output)};
#ifndef _WIN32
    arguments.emplace_back("-pthread");
#elif defined(_MSC_VER)
    // Let the object directives select the CRT. Otherwise clang++ also
    // passes -defaultlib:libcmt to link.exe even for a dynamic runtime.
    arguments.emplace_back("-nostartfiles");
    // Match the MSVC runtime used to build the CLI and its companion SDK.
#if defined(_DLL) && defined(_DEBUG)
    arguments.emplace_back("-fms-runtime-lib=dll_dbg");
#elif defined(_DLL)
    arguments.emplace_back("-fms-runtime-lib=dll");
#elif defined(_DEBUG)
    arguments.emplace_back("-fms-runtime-lib=static_dbg");
#else
    arguments.emplace_back("-fms-runtime-lib=static");
#endif
    arguments.emplace_back("-Xlinker");
    arguments.emplace_back("/STACK:8388608");
#endif
    int status{};
    try {
        status = platform::execute(driver_, arguments);
    } catch (const std::system_error &error) {
        throw std::runtime_error("Cannot launch Clang driver '" + driver_.string() + "': " + error.what());
    }
    if (status != 0) {
        throw std::runtime_error("Clang compilation failed (exit " + std::to_string(status) + ")");
    }
    if (!fs::is_regular_file(output)) {
        throw std::runtime_error("Clang did not produce an executable");
    }
}

} // namespace qilarium::cli
