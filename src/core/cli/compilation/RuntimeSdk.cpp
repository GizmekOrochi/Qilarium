/** @file RuntimeSdk.cpp
 *  @brief Resolve SDK overrides, relocated installations and local builds.
 */
#include <cli/compilation/RuntimeSdk.hpp>
#include <cli/platform/Process.hpp>

#include <stdexcept>

namespace qilarium::cli {
namespace fs = std::filesystem;
namespace {

bool valid(const RuntimeSdk &sdk) {
    return fs::is_regular_file(sdk.include / "Qilarium.hpp") &&
           fs::is_regular_file(sdk.include / "qilarium/language/packaging/EmbeddedProgram.hpp") &&
           fs::is_regular_file(sdk.library);
}

} // namespace

RuntimeSdk locateSdk(const fs::path &executable, const fs::path &include, const fs::path &library) {
    if (!include.empty() || !library.empty()) {
        RuntimeSdk explicitSdk{include, library};
        if (!valid(explicitSdk)) {
            throw std::runtime_error("Invalid runtime SDK; provide --include DIR and --runtime LIB");
        }
        return {fs::absolute(include), fs::absolute(library)};
    }
    auto bin{platform::runningExecutable(executable).parent_path()};
    // Installed CMake SDK, Makefile build and CMake build tree. The installed
    // path wins so moving a distribution never requires its original sources.
    for (auto prefix : {bin.parent_path(), bin.parent_path().parent_path()}) {
        for (auto name : {"libqilarium_core.a", "qilarium_core.lib", "libNovaC.a"}) {
            for (auto headers : {prefix / "include", prefix / "src/include"}) {
                RuntimeSdk candidate{headers, prefix / "lib" / name};
                if (valid(candidate)) {
                    return candidate;
                }
            }
        }
    }
#if defined(QILARIUM_BUILD_INCLUDE_DIR) && defined(QILARIUM_BUILD_RUNTIME_LIBRARY)
    RuntimeSdk build{QILARIUM_BUILD_INCLUDE_DIR, QILARIUM_BUILD_RUNTIME_LIBRARY};
    if (valid(build)) {
        return build;
    }
#endif
    throw std::runtime_error("Cannot find Qilarium runtime SDK; provide --include DIR and --runtime LIB");
}

} // namespace qilarium::cli
