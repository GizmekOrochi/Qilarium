/**
 * @file ControlFlow.cpp
 * @brief Pinned loop headers, sibling iteration branches and switch fall-through.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

namespace qilarium::language::detail {

Datum Execution::control(Unit unit, const std::string &action, Text tail) {
    if (action.starts_with("call.")) {
        auto expr{terminated(tail)};
        return callName(action.substr(5), expr.empty() ? Values{} : Values{evaluate(expr)});
    }
    if (action == "switch") {
        return selection(unit, tail);
    }
    if (action == "if" || action == "unless") {
        auto condition{group(tail, '(')};
        auto count{boundary(tail)};
        auto yes{tail.substr(0, count)};
        auto rest{clean(tail.substr(count))};
        if (!rest.empty() && !starts(rest, "else")) {
            throw std::invalid_argument("Expected else");
        }
        if (evaluate(condition).truth() == (action == "if")) {
            return block(slice(unit, yes));
        }
        if (!rest.empty()) {
            return block(slice(unit, clean(rest.substr(4))));
        }
        return {};
    }
    Scope local{store};
    Guard loops{machine.loops, machine.loops + 1};
    Guard active{machine.active, version};
    Expr test{}, step{};
    Text body{};
    std::int64_t remaining{};
    if (action == "for") {
        auto parts{split(group(tail, '('), ';')};
        if (parts.size() != 3) {
            throw std::invalid_argument("Invalid for header");
        }
        if (!parts[0].empty()) {
            auto clause{std::make_shared<const source::Source>("for", "for", std::string(parts[0]) + ";")};
            statement({clause, 0, clause->text.size()});
        }
        if (!parts[1].empty()) {
            test = parse(parts[1]);
        }
        if (!parts[2].empty()) {
            step = parse(parts[2]);
        }
        body = tail;
    } else if (action == "while") {
        test = parse(group(tail, '('));
        body = tail;
    } else if (action == "do") {
        body = tail.substr(0, boundary(tail));
        tail = clean(tail.substr(body.size()));
        if (word(tail) != "while") {
            throw std::invalid_argument("Expected while");
        }
        test = parse(group(tail, '('));
        finish(terminated(tail));
    } else if (action == "repeat") {
        auto delimiter{tail.find('{')};
        if (delimiter == Text::npos) {
            throw std::invalid_argument("Expected repeat block");
        }
        auto count{clean(tail.substr(0, delimiter))};
        if (count.ends_with("times")) {
            count = clean(count.substr(0, count.size() - 5));
        }
        remaining = evaluate(count).transport().asInt64();
        body = tail.substr(delimiter);
    } else {
        throw std::invalid_argument("Unknown control flow " + action);
    }
    if (body.empty()) {
        throw std::invalid_argument("Missing loop body");
    }
    auto bodyUnit{slice(unit, body)};
    Datum last{};
    for (std::size_t iteration{};; ++iteration) {
        machine.active = version;
        if (action == "repeat") {
            if (remaining <= 0) {
                break;
            }
            --remaining;
        }
        if (test && action != "do" && !evaluate(test).truth()) {
            break;
        }
        if (iteration >= static_cast<std::size_t>(rules.essentials().controlFlow().maxLoopIterations)) {
            throw std::runtime_error("Loop iteration limit");
        }
        try {
            last = block(bodyUnit);
        } catch (const Continue &) {
            // The step or trailing condition must still run.
        } catch (const Break &) {
            break;
        }
        machine.active = version;
        if (step) {
            evaluate(step);
        }
        if (action == "do" && !evaluate(test).truth()) {
            break;
        }
    }
    return last;
}

Datum Execution::selection(Unit unit, Text tail) {
    auto selected{evaluate(group(tail, '('))};
    auto body{clean(group(tail, '{'))};
    finish(tail);
    std::vector<std::optional<Unit>> parts{};
    std::optional<std::size_t> first{}, fallback{};
    while (!body.empty()) {
        if (starts(body, "case") || starts(body, "default")) {
            auto kind{word(body)};
            auto colon{body.find(':')};
            if (colon == Text::npos) {
                throw std::invalid_argument("Expected case colon");
            }
            auto label{clean(body.substr(0, colon))};
            if (kind == "default") {
                if (fallback || !label.empty()) {
                    throw std::invalid_argument("Invalid default label");
                }
                fallback = parts.size();
            } else if (!first && binary("==", selected, evaluate(label)).truth()) {
                first = parts.size();
            }
            parts.emplace_back();
            body = clean(body.substr(colon + 1));
        } else {
            auto end{boundary(body)};
            parts.emplace_back(slice(unit, body.substr(0, end)));
            body = clean(body.substr(end));
        }
    }
    Scope local{store};
    Guard switches{machine.switches, machine.switches + 1};
    Datum last{};
    try {
        for (auto i{first.value_or(fallback.value_or(parts.size()))}; i < parts.size(); ++i) {
            if (parts[i]) {
                last = sequence(*parts[i]);
            }
        }
    } catch (const Break &) {
    }
    return last;
}

} // namespace qilarium::language::detail
