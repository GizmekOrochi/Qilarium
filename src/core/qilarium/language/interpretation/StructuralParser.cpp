/**
 * @file StructuralParser.cpp
 * @brief Defer tokenization of bodies until the corresponding control path executes.
 */
#include <internal/qilarium/language/interpretation/SourceRanges.hpp>

#include <qilarium/language/interpretation/StructuralParser.hpp>

namespace qilarium::language::detail {

std::size_t skip(Text s, std::size_t i) {
    while (i < s.size()) {
        if (std::isspace(static_cast<unsigned char>(s[i]))) {
            ++i;
            continue;
        }
        if (s.substr(i, 2) == "//") {
            i = s.find('\n', i + 2);
            if (i == Text::npos) {
                return s.size();
            }
        } else if (s.substr(i, 2) == "/*") {
            i = s.find("*/", i + 2);
            if (i == Text::npos) {
                throw std::invalid_argument("Unterminated block comment");
            }
            i += 2;
        } else {
            break;
        }
    }
    return i;
}

namespace {

std::size_t quoted(Text s, std::size_t start) {
    for (auto i{start + 1}; i < s.size(); ++i) {
        if (s[i] == s[start]) {
            return i;
        }
        if (s[i] == '\\') {
            ++i;
        }
    }
    throw std::invalid_argument("Unterminated quote");
}

constexpr Text opens{"({["};
constexpr Text closes{")}]"};

} // namespace

std::size_t matching(Text s, std::size_t at) {
    if (at >= s.size() || opens.find(s[at]) == Text::npos) {
        throw std::invalid_argument("Expected group");
    }
    std::string stack{};
    for (auto i{at}; (i = skip(s, i)) < s.size(); ++i) {
        auto ch{s[i]};
        if (ch == '"' || ch == '\'') {
            i = quoted(s, i);
            continue;
        }
        if (auto pos{opens.find(ch)}; pos != Text::npos) {
            stack += closes[pos];
        }
        if (closes.find(ch) == Text::npos) {
            continue;
        }
        if (ch != stack.back()) {
            throw std::invalid_argument("Mismatched delimiters");
        }
        stack.pop_back();
        if (stack.empty()) {
            return i;
        }
    }
    throw std::invalid_argument("Unterminated group");
}

Text group(Text &s, char delimiter) {
    s = clean(s);
    if (s.empty() || s.front() != delimiter) {
        throw std::invalid_argument(std::string("Expected ") + delimiter);
    }
    auto end{matching(s, 0)};
    auto contents{s.substr(1, end - 1)};
    s = clean(s.substr(end + 1));
    return contents;
}

std::vector<Text> split(Text s, char delimiter) {
    std::vector<Text> result{};
    std::size_t start{};
    for (std::size_t i{}; (i = skip(s, i)) < s.size(); ++i) {
        if (s[i] == delimiter) {
            result.push_back(clean(s.substr(start, i - start)));
            start = i + 1;
        } else if (s[i] == '"' || s[i] == '\'') {
            i = quoted(s, i);
        } else if (opens.find(s[i]) != Text::npos) {
            i = matching(s, i);
        }
    }
    result.push_back(clean(s.substr(start)));
    return result;
}

std::size_t boundary(Text s, std::size_t depth) {
    if (depth > 128) {
        throw std::invalid_argument("Too many nested control statements");
    }
    // Match dangling else to the nearest if, even in an unbraced body.
    if (starts(s, "if") || starts(s, "for") || starts(s, "while") || starts(s, "switch")) {
        auto rest{s};
        auto name{word(rest)};
        if (rest.starts_with('(')) {
            group(rest, '(');
            if (rest.empty()) {
                throw std::invalid_argument("Missing control body");
            }
            auto end{static_cast<std::size_t>(rest.data() - s.data()) + boundary(rest, depth + 1)};
            auto next{skip(s, end)};
            if (name == "if" && starts(s.substr(next), "else")) {
                auto body{skip(s, next + 4)};
                return body + boundary(s.substr(body), depth + 1);
            }
            return end;
        }
    }
    if (starts(s, "do")) {
        auto body{skip(s, 2)};
        auto tail{skip(s, body + boundary(s.substr(body), depth + 1))};
        if (!starts(s.substr(tail), "while")) {
            throw std::invalid_argument("Expected while after do");
        }
        auto end{skip(s, matching(s, skip(s, tail + 5)) + 1)};
        if (end == s.size() || s[end] != ';') {
            throw std::invalid_argument("Missing do-while terminator");
        }
        return end + 1;
    }
    bool initializer{};
    for (std::size_t i{}; (i = skip(s, i)) < s.size(); ++i) {
        auto ch{s[i]};
        if (ch == ';') {
            return i + 1;
        }
        if (ch == '=') {
            initializer = true;
        }
        if (ch == '"' || ch == '\'') {
            i = quoted(s, i);
            continue;
        }
        if (opens.find(ch) != Text::npos) {
            i = matching(s, i);
            if (ch == '{' && !initializer) {
                auto next{skip(s, i + 1)};
                if (starts(s, "struct") || starts(s, "enum") || starts(s, "export")) {
                    if (next < s.size() && s[next] == ';') {
                        return next + 1;
                    }
                }
                return i + 1;
            }
        } else if (closes.find(ch) != Text::npos) {
            throw std::invalid_argument("Unexpected closing delimiter");
        }
    }
    throw std::invalid_argument("Expected statement terminator");
}

} // namespace qilarium::language::detail

namespace qilarium::language {

void StructuralParser::add(BoundaryRule rule) {
    if (!rule) {
        throw std::invalid_argument("Empty boundary rule");
    }
    rules_.push_back(std::move(rule));
}

std::optional<InterpretationUnit> StructuralParser::next(const InterpretationUnit &remaining) const {
    auto input{detail::text(remaining)};
    auto offset{detail::skip(input)};
    if (offset == input.size()) {
        return std::nullopt;
    }
    auto begin{remaining.begin + offset};
    for (auto &rule : rules_) {
        if (auto end{rule(remaining, begin)}) {
            if (*end <= begin || *end > remaining.end) {
                throw std::invalid_argument("Invalid custom boundary");
            }
            return InterpretationUnit{remaining.source, begin, *end};
        }
    }
    return InterpretationUnit{remaining.source, begin, begin + detail::boundary(input.substr(offset))};
}

} // namespace qilarium::language
