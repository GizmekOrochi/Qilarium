/** @file SourceReader.cpp
 *  @brief Source loading shared by file execution, inspection and packaging.
 */
#include <cli/source/SourceReader.hpp>

#include <fstream>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace qilarium::cli {
namespace fs = std::filesystem;

std::string readBytes(const fs::path &path) {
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
    return text;
}

source::Source readFile(const fs::path &path) {
    auto text = readBytes(path);
    return {fs::canonical(path).string(), path.string(), std::move(text)};
}

source::Source readSource(std::string_view operand, std::istream &input) {
    if (operand != "-") {
        return readFile(fs::path{operand});
    }
    return {"<stdin>", "<stdin>", std::string(std::istreambuf_iterator<char>(input), {})};
}

fs::path relativeToRoot(const fs::path &file, const fs::path &root) {
    auto relative = file.lexically_relative(root);
    if (relative.empty() || relative.is_absolute() || *relative.begin() == "..") {
        return {};
    }
    return relative;
}

} // namespace qilarium::cli
