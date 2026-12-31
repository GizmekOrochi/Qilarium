/**
 * @file Interpreter.cpp
 * @brief Pin grammar per unit and retain the actual interpretation tree.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

#include <algorithm>

namespace qilarium::language::detail {
namespace {

struct SourceError final : std::runtime_error {
    using std::runtime_error::runtime_error;
};

SourceError located(const Unit &unit, const std::exception &e) {
    auto &src{*unit.source};
    auto line{std::count(src.text.begin(), src.text.begin() + unit.begin, '\n') + 1};
    return SourceError((src.name.empty() ? src.id : src.name) + ":" + std::to_string(line) + ": " + e.what());
}

} // namespace

Execution::Execution(
    Machine &state, ProgramState &program, const PreparedLanguage &prepared, runtime::RuntimeContext &context)
    : machine{state}, program{program}, store{*program.state_}, pinned{prepared}, rules{pinned.rules()},
      engine{rules.engine()}, runtime{context}, history{*machine.history}, version{prepared.version()} {}

void Execution::require(const std::string &id) const {
    if (!engine.hasFeature(id)) {
        throw std::invalid_argument("Feature unavailable: " + id);
    }
}

Expr Execution::parse(Text input) {
    auto key{std::make_pair(version, std::string(clean(input)))};
    if (auto it{machine.expressions.find(key)}; it != machine.expressions.end()) {
        return it->second;
    }
    auto parsed{engine.parseAs<Expr>(key.second, domain)};
    if (machine.expressions.size() >= 2048) {
        machine.expressions.clear();
    }
    machine.expressions.emplace(std::move(key), parsed);
    return parsed;
}

Datum Execution::sequence(Unit range) {
    Datum last{};
    while (range.begin < range.end) {
        auto prepared{history.prepare(machine.active)};
        std::optional<Unit> next{};
        try {
            next = prepared->rules().boundaries().next(range);
        } catch (const std::exception &error) {
            throw located(range, error);
        }
        if (!next) {
            break;
        }
        range.begin = next->end;
        if (prepared.get() == &pinned) {
            last = enter(*next);
        } else {
            runtime::RuntimeContext context{prepared->rules().engine().runtime()};
            Execution child{machine, program, *prepared, context};
            last = child.enter(*next);
        }
    }
    return last;
}

Datum Execution::enter(Unit unit) {
    if (machine.depth >= 128) {
        throw std::runtime_error("Interpretation depth limit");
    }
    Guard depth{machine.depth, machine.depth + 1};
    auto id{machine.tree.enter(machine.parent, version, unit)};
    Guard parent{machine.parent, std::optional{id}};

    struct Leave {
        Machine &state;
        InterpretationId id{};

        ~Leave() {
            state.tree.leave(id, state.active);
        }
    } leave{machine, id};

    try {
        if (engine.startDomain() != domain && !engine.startDomain().empty()) {
            auto ast{engine.parse(std::string(text(unit)))};
            return {Type{version, "native", "native"}, runtime.eval(*ast)};
        }
        return statement(unit);
    } catch (const SourceError &) {
        throw;
    } catch (const std::exception &error) {
        throw located(unit, error);
    }
}

} // namespace qilarium::language::detail

namespace qilarium::language {

class Interpreter::State : public detail::Machine {
public:
    /**
     * @brief Custom engine programs can reuse runtime bindings between calls.
     */
    runtime::RuntimeContext &context(std::shared_ptr<const PreparedLanguage> rules) {
        if (rules != customRules) {
            customRuntime = std::make_unique<runtime::RuntimeContext>(rules->rules().engine().runtime());
            customRules = std::move(rules);
        }
        return *customRuntime;
    }
};

Interpreter::Interpreter(std::shared_ptr<VersionHistory> history) : state_{std::make_unique<State>()} {
    if (!history) {
        throw std::invalid_argument("Missing language history");
    }
    state_->history = std::move(history);
    state_->active = state_->history->root();
}

Interpreter::~Interpreter() = default;

const InterpretationTree &Interpreter::tree() const noexcept {
    return state_->tree;
}

VersionId Interpreter::version() const noexcept {
    return state_->active;
}

void Interpreter::activate(VersionId id) {
    state_->history->get(id);
    state_->active = id;
}

ProgramState &Interpreter::program() noexcept {
    return state_->program;
}

void Interpreter::setInput(std::istream &in) noexcept {
    state_->input = &in;
}

void Interpreter::setOutput(std::ostream &out) noexcept {
    state_->output = &out;
}

void Interpreter::addModule(source::Source module) {
    auto key{module.id.empty() ? module.name : module.id};
    if (key.empty() ||
        !state_->modules.emplace(key, std::make_shared<const source::Source>(std::move(module))).second) {
        throw std::invalid_argument("Missing or repeated module id " + key);
    }
}

runtime::Value Interpreter::run(const source::Source &input) {
    return run(input, version());
}

runtime::Value Interpreter::run(const source::Source &input, VersionId id) {
    if (state_->depth) {
        throw std::logic_error("Reentrant interpreter run");
    }
    activate(id);
    state_->pendingMain = false;
    auto prepared{state_->history->prepare(id)};
    detail::Execution root{*state_, program(), *prepared, state_->context(prepared)};
    InterpretationUnit unit{std::make_shared<const source::Source>(input), 0, input.text.size()};
    try {
        auto result{root.sequence(unit)};
        if (state_->pendingMain) {
            auto rules{state_->history->prepare(version())};
            runtime::RuntimeContext ctx{rules->rules().engine().runtime()};
            detail::Execution entry{*state_, program(), *rules, ctx};
            result = entry.callName("main", {});
        }
        return result.exportValue();
    } catch (const detail::Returned &r) {
        return r.value.exportValue();
    }
}

runtime::Value Interpreter::execute(const InterpretationUnit &unit, InterpretationContext &context) {
    if (&context.history() != state_->history.get() || context.version() != context.pinned().version()) {
        throw std::invalid_argument("Execution requires a matching history and pinned version");
    }
    activate(context.version());
    detail::Execution execution{*state_, context.program(), context.pinned(), context.runtime()};
    try {
        auto value{execution.enter(unit)};
        context.activate(version());
        return value.exportValue();
    } catch (const detail::Returned &r) {
        context.activate(version());
        return r.value.exportValue();
    }
}

} // namespace qilarium::language
