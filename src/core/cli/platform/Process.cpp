/** @file Process.cpp
 *  @brief Find the current executable and invoke a child process without a shell.
 */
#include <cli/platform/Process.hpp>

#include <cerrno>
#include <system_error>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
extern char **environ;
#endif

namespace qilarium::cli::platform {
namespace fs = std::filesystem;

fs::path runningExecutable(const fs::path &fallback) {
#ifdef _WIN32
    std::wstring buffer(32768, L'\0');
    auto count{GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()))};
    if (count && count < buffer.size()) {
        buffer.resize(count);
        return fs::path(buffer);
    }
#elif defined(__APPLE__)
    std::uint32_t count{};
    _NSGetExecutablePath(nullptr, &count);
    std::vector<char> buffer(count);
    if (count && _NSGetExecutablePath(buffer.data(), &count) == 0) {
        return fs::canonical(buffer.data());
    }
#elif defined(__linux__)
    std::error_code error{};
    auto path{fs::read_symlink("/proc/self/exe", error)};
    if (!error) {
        return path;
    }
#endif
    return fs::absolute(fallback);
}

#ifdef _WIN32
// Quote according to the Windows C runtime argv decoding rules, not cmd.exe.
static std::wstring quote(const std::wstring &arg) {
    std::wstring result{L"\""};
    std::size_t slashes{};
    for (auto ch : arg) {
        if (ch == L'\\') {
            ++slashes;
            continue;
        }
        result.append(ch == L'"' ? 2 * slashes + 1 : slashes, L'\\');
        slashes = 0;
        result += ch;
    }
    result.append(2 * slashes, L'\\');
    return result + L'"';
}
#endif

int execute(const fs::path &driver, const std::vector<fs::path> &arguments) {
#ifdef _WIN32
    auto command{quote(driver.wstring())};
    for (auto &arg : arguments) {
        command += L" " + quote(arg.wstring());
    }
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &startup, &process)) {
        throw std::system_error(static_cast<int>(GetLastError()), std::system_category());
    }
    CloseHandle(process.hThread);
    DWORD status{};
    auto waited{WaitForSingleObject(process.hProcess, INFINITE)};
    auto read{GetExitCodeProcess(process.hProcess, &status)};
    CloseHandle(process.hProcess);
    if (waited != WAIT_OBJECT_0 || !read) {
        throw std::runtime_error("Cannot wait for child process");
    }
    return status == 0 ? 0 : 1;
#else
    std::vector<std::string> storage{driver.string()};
    for (auto &arg : arguments) {
        storage.push_back(arg.string());
    }
    std::vector<char *> argv{};
    for (auto &arg : storage) {
        argv.push_back(arg.data());
    }
    argv.push_back(nullptr);
    pid_t pid{};
    int error{posix_spawnp(&pid, argv.front(), nullptr, nullptr, argv.data(), environ)};
    if (error) {
        throw std::system_error(error, std::generic_category());
    }
    int status{};
    while (waitpid(pid, &status, 0) == -1) {
        if (errno != EINTR) {
            throw std::runtime_error("Cannot wait for child process");
        }
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
#endif
}

} // namespace qilarium::cli::platform
