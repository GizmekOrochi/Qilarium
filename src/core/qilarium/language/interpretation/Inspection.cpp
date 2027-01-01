/**
 * @file Inspection.cpp
 * @brief Read-only analysis shares source boundaries and the interpreter's expression domain.
 */
#include <qilarium/language/interpretation/Inspection.hpp>

#include <internal/qilarium/language/features/Contributions.hpp>
#include <internal/qilarium/language/interpretation/SourceRanges.hpp>

#include <algorithm>
#include <array>
#include <set>

namespace qilarium::language {
namespace {

using namespace detail;
using Node = SyntaxNode;

struct LocatedError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct Nesting {
    unsigned depth{}, loops{}, switches{};
};

bool identifier(Text s) {
    return !s.empty() && ident(s[0]) && !std::isdigit(static_cast<unsigned char>(s[0]));
}

Text terminated(Text input) {
    if (!input.ends_with(';')) {
        throw std::invalid_argument("Expected ';'");
    }
    return clean(input.substr(0, input.size() - 1));
}

void done(Text rest) {
    if (!rest.empty()) {
        throw std::invalid_argument("Unexpected text " + std::string(rest.substr(0, 40)));
    }
}

/**
 * @class Inspector
 * @brief An inspector never constructs an interpreter or calls a user-supplied handler.
 */
class Inspector {
    const BuildContext &rules;
    const source::Source &file;
    Inspection result{};
    std::set<std::string, std::less<>> types{}; // Types declared during inspection, not a second registry.
    bool known(std::string_view name) const {
        return types.contains(name) || rules.knowsType(name);
    }
    bool dynamic{};

    [[noreturn]] void error(Text at, const std::exception &e) const {
        auto offset{static_cast<std::size_t>(at.data() - file.text.data())};
        auto line{std::count(file.text.begin(), file.text.begin() + offset, '\n') + 1};
        auto previous{offset ? file.text.rfind('\n', offset - 1) : Text::npos};
        auto column{previous == Text::npos ? offset + 1 : offset - previous};
        throw LocatedError(
            (file.name.empty() ? file.id : file.name) + ":" + std::to_string(line) + ":" + std::to_string(column) +
            ": " + e.what());
    }

    Node deferred(Text input) {
        ++result.deferred;
        return {"Deferred", std::string(input)};
    }

    Node project(const Expr &expr) {
        static constexpr std::array names{
            "Name", "Literal", "Prefix", "Postfix", "Binary", "Conditional", "Member", "Call", "Index", "List", "Cast"};
        Node n{names.at(static_cast<std::size_t>(expr->form)), expr->name};
        if (expr->form == Form::Literal) {
            n.value += " " + expr->value;
        }
        if (expr->form == Form::Member) {
            n.value = expr->value + n.value;
        }
        if (expr->form == Form::Call) {
            auto &target{expr->children.front()};
            const auto &method{target->name};
            const bool declaration{method == "primitive" || method == "packed" || method == "layout" ||
                                   method == "codec"};
            const bool extension{declaration || method == "add" || method == "addGeneric" ||
                                 method == "addUnary" || method == "addGenericUnary" || method == "alias" ||
                                 method == "infix" || method == "activate" || method == "define" ||
                                 method == "literal" || method == "role" || method == "bitcast" ||
                                 method == "remove" || method == "replace" || method == "set"};
            if ((target->form == Form::Member && extension) || method == "interpret") {
                dynamic = true;
                if (declaration && expr->children.size() > 1 && expr->children[1]->form == Form::Literal &&
                    rules.isRole(TypeRole::Text, expr->children[1]->name)) {
                    types.insert(expr->children[1]->value);
                }
            }
        }
        for (auto &child : expr->children) {
            n.children.push_back(project(child));
        }
        return n;
    }

    Node expression(Text input) {
        if (input.empty()) {
            throw std::invalid_argument("Missing expression");
        }
        try {
            return project(rules.engine().parseAs<Expr>(std::string(input), domain));
        } catch (const std::exception &e) {
            if (dynamic) {
                return deferred(input);
            }
            error(input, e);
        }
    }

    std::string typeName(Text &tail) const {
        std::string name{word(tail)};
        if (name == "enum" || name == "struct") {
            name = word(tail);
        }
        if (name.size() > 1 && name.starts_with('V') && tail.starts_with("::")) {
            name += "::" + std::string(historicalType(tail));
        } else if (!known(name)) {
            throw std::invalid_argument("Unknown type " + name);
        }
        while (tail.starts_with('*')) {
            name += '*';
            tail = clean(tail.substr(1));
        }
        return name;
    }

    Node declaration(Text s, Nesting context, bool constant, bool header = false) {
        auto type{typeName(s)};
        auto peek{s};
        auto id{word(peek)};
        if (!header && peek.starts_with('(')) {
            if (known(id) || rules.engine().lexer().isKeyword(std::string(id))) {
                throw std::invalid_argument("Reserved name " + std::string(id));
            }
            auto parameters{clean(group(peek, '('))};
            Node fn{"Function", type + " " + std::string(id)};
            std::set<Text> seen{};
            if (!parameters.empty() && rules.kind(parameters) != TypeKind::Void) {
                for (auto parameter : split(parameters, ',')) {
                    auto paramType{typeName(parameter)};
                    auto name{word(parameter)};
                    done(parameter);
                    if (!seen.insert(name).second) {
                        throw std::invalid_argument("Duplicate parameter");
                    }
                    fn.children.push_back({"Parameter", paramType + " " + std::string(name)});
                }
            }
            auto body{group(peek, '{')};
            done(peek);
            fn.children.push_back(sequence(body, {context.depth, 0, 0}));
            return fn;
        }
        Node declarations{constant ? "Constant" : "Declaration", type};
        for (auto part : split(header ? s : terminated(s), ',')) {
            auto name{std::string(word(part))};
            if (known(name) || rules.engine().lexer().isKeyword(name)) {
                throw std::invalid_argument("Reserved name " + name);
            }
            Node variable{"Binding", name};
            if (part.starts_with('[')) {
                auto size{clean(group(part, '['))};
                Node array{"Array"};
                if (!size.empty()) {
                    array.children.push_back(expression(size));
                }
                variable.children.push_back(std::move(array));
            }
            if (part.starts_with('=')) {
                variable.children.push_back(expression(clean(part.substr(1))));
            } else {
                done(part);
                if (constant || rules.kind(type) == TypeKind::Inferred) {
                    throw std::invalid_argument("Initializer required");
                }
            }
            declarations.children.push_back(std::move(variable));
        }
        return declarations;
    }

    Node define(Text kind, Text tail) {
        tail = terminated(tail);
        if (kind == "typedef") {
            auto target{typeName(tail)};
            std::string id{word(tail)};
            done(tail);
            types.insert(id);
            return {"TypeAlias", target + " " + id};
        }
        std::string id{word(tail)};
        auto body{group(tail, '{')};
        done(tail);
        Node definition{kind == "struct" ? "Struct" : "Enum", id};
        std::set<Text> seen{};
        for (auto part : split(body, kind == "struct" ? ';' : ',')) {
            if (part.empty()) {
                continue;
            }
            std::string fieldType{};
            if (kind == "struct") {
                fieldType = typeName(part) + " ";
            }
            auto field{word(part)};
            if (!seen.insert(field).second) {
                throw std::invalid_argument("Duplicate member");
            }
            Node child{kind == "struct" ? "Field" : "Enumerator", fieldType + std::string(field)};
            if (kind == "enum" && part.starts_with('=')) {
                child.children.push_back(expression(clean(part.substr(1))));
            } else {
                done(part);
            }
            definition.children.push_back(std::move(child));
        }
        if (kind == "struct" && seen.empty()) {
            throw std::invalid_argument("Empty structure");
        }
        types.insert(id);
        return definition;
    }

    bool isDeclaration(Text text) const {
        if (!identifier(text)) {
            return false;
        }
        auto type{word(text)};
        if (type.starts_with('V') && text.starts_with("::")) {
            type = historicalType(text);
            if (!identifier(text) && !text.starts_with('*')) {
                return false;
            }
        }
        return known(type) && !text.starts_with('(');
    }

    Node statement(Text s, Nesting context) {
        if (++context.depth > 128) {
            throw std::invalid_argument("Inspection nesting limit");
        }
        if (s == ";") {
            return {"Empty"};
        }
        if (s.starts_with('{')) {
            auto body{group(s, '{')};
            done(s);
            return sequence(body, context);
        }
        auto tail{s};
        auto first{identifier(s) ? word(tail) : Text{}};
        auto action{rules.action(first)};
        if (action == "export") {
            return {"Export", {}, {statement(tail, context)}};
        }
        if (action == "import") {
            auto module{expression(terminated(tail))};
            dynamic = true;
            return {"Import", {}, {std::move(module)}};
        }
        if (action == "return") {
            Node n{"Return"};
            auto value{terminated(tail)};
            if (!value.empty()) {
                n.children.push_back(expression(value));
            }
            return n;
        }
        if (action == "break" || action == "continue") {
            done(terminated(tail));
            if (!context.loops && !(action == "break" && context.switches)) {
                throw std::invalid_argument("Unexpected " + action);
            }
            return {action == "break" ? "Break" : "Continue"};
        }
        if (action == "typedef" || ((action == "struct" || action == "enum") && tail.find('{') < tail.find('='))) {
            return define(action, tail);
        }
        if (action == "const") {
            return declaration(tail, context, true);
        }
        if (action == "struct" || action == "enum" || isDeclaration(s)) {
            return declaration(s, context, false);
        }
        if (action == "if") {
            auto test{expression(group(tail, '('))};
            auto end{boundary(tail)};
            Node conditional{"If", {}, {std::move(test), statement(tail.substr(0, end), context)}};
            auto other{clean(tail.substr(end))};
            if (!other.empty()) {
                if (word(other) != "else" || other.empty()) {
                    throw std::invalid_argument("Expected else body");
                }
                conditional.children.push_back(statement(other, context));
            }
            return conditional;
        }
        if (action == "for" || action == "while" || action == "do") {
            ++context.loops;
            if (action == "do") {
                auto end{boundary(tail)};
                auto body{statement(tail.substr(0, end), context)};
                tail = clean(tail.substr(end));
                if (word(tail) != "while") {
                    throw std::invalid_argument("Expected while");
                }
                auto test{expression(group(tail, '('))};
                done(terminated(tail));
                return {"DoWhile", {}, {std::move(body), std::move(test)}};
            }
            auto header{group(tail, '(')};
            if (action == "while") {
                return {"While", {}, {expression(header), statement(tail, context)}};
            }
            auto parts{split(header, ';')};
            if (parts.size() != 3) {
                throw std::invalid_argument("Invalid for header");
            }
            Node loop{"For"};
            for (std::size_t i{}; i < parts.size(); ++i) {
                if (parts[i].empty()) {
                    loop.children.push_back({"Empty"});
                } else if (!i && isDeclaration(parts[i])) {
                    loop.children.push_back(declaration(parts[i], context, false, true));
                } else {
                    loop.children.push_back(expression(parts[i]));
                }
            }
            loop.children.push_back(statement(tail, context));
            return loop;
        }
        if (action == "switch") {
            auto key{expression(group(tail, '('))};
            auto body{group(tail, '{')};
            done(tail);
            ++context.switches;
            return {"Switch", {}, {std::move(key), sequence(body, context, true)}};
        }
        if (!s.ends_with(';') && dynamic) {
            return deferred(s);
        }
        return {"Expression", {}, {expression(terminated(s))}};
    }

    Node sequence(Text input, Nesting context, bool labels = false) {
        Node node{"Block"};
        bool fallback{};
        while (!input.empty()) {
            try {
                input = clean(input);
                if (input.empty()) {
                    break;
                }
                if (labels && (starts(input, "case") || starts(input, "default"))) {
                    auto kind{word(input)};
                    auto end{input.find(':')};
                    if (end == Text::npos) {
                        throw std::invalid_argument("Expected case colon");
                    }
                    if (kind == "case") {
                        node.children.push_back({"Case", {}, {expression(input.substr(0, end))}});
                    } else {
                        if (fallback || end) {
                            throw std::invalid_argument("Invalid default label");
                        }
                        fallback = true;
                        node.children.push_back({"Default"});
                    }
                    input = input.substr(end + 1);
                    continue;
                }
                auto n{boundary(input)};
                node.children.push_back(statement(input.substr(0, n), context));
                input.remove_prefix(n);
            } catch (const LocatedError &) {
                throw;
            } catch (const std::exception &e) {
                error(input, e);
            }
        }
        return node;
    }

public:
    Inspector(const source::Source &input, const PreparedLanguage &prepared) : rules{prepared.rules()}, file{input} {}

    Inspection run() {
        result.root = sequence(file.text, {});
        result.root.kind = "Program";
        return std::move(result);
    }
};

} // namespace

Inspection inspect(const source::Source &source, const PreparedLanguage &rules) {
    return Inspector(source, rules).run();
}

InputState inputState(std::string_view input) {
    using namespace detail;
    try {
        input = clean(input);
        char last{};
        bool initializer{};
        for (std::size_t pos{}; (pos = skip(input, pos)) < input.size(); ++pos) {
            char ch{input[pos]};
            if (ch == '"' || ch == '\'') {
                while (++pos < input.size() && input[pos] != ch) {
                    if (input[pos] == '\\') {
                        ++pos;
                    }
                }
                if (pos >= input.size()) {
                    return InputState::Incomplete;
                }
            } else if (ch == '(' || ch == '[' || ch == '{') {
                pos = matching(input, pos);
            } else if (ch == ')' || ch == ']' || ch == '}') {
                throw std::invalid_argument("Unexpected closing delimiter");
            } else if (ch == '=') {
                initializer = true;
            } else if (ch == ';') {
                initializer = false;
            }
            last = input[pos];
        }
        if (!last) {
            return InputState::Complete;
        }
        if (starts(input, "do")) {
            auto body{clean(input.substr(2))};
            if (body.empty() || (body.starts_with('{') && skip(body, matching(body, 0) + 1) == body.size())) {
                return InputState::Incomplete;
            }
        }
        if (starts(input, "if") || starts(input, "while") || starts(input, "for") || starts(input, "switch")) {
            auto tail{input};
            word(tail);
            if (tail.starts_with('(') && skip(tail, matching(tail, 0) + 1) == tail.size()) {
                return InputState::Incomplete;
            }
        }
        if (last == ';') {
            return InputState::Complete;
        }
        if (last == '}' && !initializer && !starts(input, "struct") && !starts(input, "enum")) {
            return InputState::Complete;
        }
        return InputState::NeedsTerminator;
    } catch (const std::invalid_argument &issue) {
        if (Text(issue.what()).starts_with("Unterminated")) {
            return InputState::Incomplete;
        }
        throw;
    }
}

} // namespace qilarium::language
