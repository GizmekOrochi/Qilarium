/** @file Compiler.cpp
 *  @brief Stage native builds beside the output so a failed link leaves it intact.
 */
#include <cli/compilation/Compiler.hpp>
#include <cli/compilation/ClangBackend.hpp>
#include <cli/compilation/Launcher.hpp>
#include <cli/compilation/SourceBundle.hpp>

#include <fstream>
#include <random>
#include <stdexcept>
#include <utility>

namespace qilarium::cli {
namespace fs = std::filesystem;
namespace {

class TemporaryDirectory {
public:
    explicit TemporaryDirectory(const fs::path &parent) {
        std::random_device random{};
        for (unsigned attempt{}; attempt < 64; ++attempt) {
            auto candidate{parent / (".qilarium-build-" + std::to_string(random()) + "-" + std::to_string(random()))};
            if (fs::create_directory(candidate)) {
                path = std::move(candidate);
                return;
            }
        }
        throw std::runtime_error("Cannot create a temporary compilation directory");
    }
    ~TemporaryDirectory() {
        std::error_code error{};
        fs::remove_all(path, error);
    }
    TemporaryDirectory(const TemporaryDirectory &) = delete;
    fs::path path{};
};

fs::path outputPath(const CompileOptions &options, const SourceBundle &bundle, const RuntimeSdk &sdk) {
    auto output{options.output.empty() ? fs::path(bundle.entry.path).stem() : options.output};
#ifdef _WIN32
    if (output.extension() != ".exe") {
        output += ".exe";
    }
#endif
    output = fs::absolute(output).lexically_normal();
    if (!fs::is_directory(output.parent_path())) {
        throw std::runtime_error("Output directory does not exist");
    }
    if (fs::exists(output)) {
        if (!fs::is_regular_file(output)) {
            throw std::runtime_error("Output is not a regular file");
        }
        for (const auto &file : bundle.inputs) {
            if (fs::equivalent(output, file)) {
                throw std::invalid_argument("Output would overwrite an embedded source");
            }
        }
    }
    if (fs::exists(output) && fs::equivalent(output, sdk.library)) {
        throw std::invalid_argument("Output would overwrite the Qilarium runtime library");
    }
    return output;
}

} // namespace

fs::path compile(const CompileOptions &options) {
    const auto bundle = loadBundle(options.input, options.modules);
    const auto sdk = locateSdk(options.executable, options.include, options.runtime);
    const auto output = outputPath(options, bundle, sdk);
    TemporaryDirectory scratch{output.parent_path()};
    auto launcher{scratch.path / "launcher.cpp"};
    // A staged executable is always separate from the generated source.
#ifdef _WIN32
    auto staged{scratch.path / "program.exe"};
#else
    auto staged{scratch.path / "program"};
#endif
    {
        std::ofstream out{launcher, std::ios::binary};
        if (!out) {
            throw std::runtime_error("Cannot write generated launcher");
        }
        writeLauncher(out, bundle.entry, bundle.modules);
        out.close();
        if (!out) {
            throw std::runtime_error("Cannot finish generated launcher");
        }
    }
    ClangBackend{options.clang}.build(launcher, staged, sdk);
    // Publish only after a successful link. Existing outputs survive compiler errors.
    fs::rename(staged, output);
    return output;
}

} // namespace qilarium::cli
