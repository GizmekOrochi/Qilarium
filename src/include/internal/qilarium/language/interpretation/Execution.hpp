/**
 * @file Execution.hpp
 * @brief Private boundary between installed syntax, program storage and execution.
 */
#pragma once

#include "../features/ScalarRules.hpp"
#include "SourceRanges.hpp"

#include <qilarium/language/Language.hpp>
#include <deque>
#include <set>
#include <iostream>

namespace qilarium::language::detail {

using Raw = runtime::Value;
using Type = TypeRevision;
struct Cell;
using Location = std::shared_ptr<Cell>;

/**
 * @struct Handle
 * @brief Handles are values. Only a live language handle advances the interpreter's head.
 */
struct Handle {
    std::string kind{};
    VersionId version{};
    std::string key{}, property{};
    bool live{};
    std::weak_ptr<Cell> branch{};
};

/**
 * @struct Datum
 * @brief An lvalue carries a weak path back to its storage. Stored copies drop this path.
 */
struct Datum {
    Type type{0, "void", "void", TypeKind::Void};
    Raw managed{}; /**< Text, callables and native objects only. */
    std::vector<std::pair<std::string, Location>> fields{};
    std::weak_ptr<Cell> target{}, place{};
    Handle meta{};
    ScalarInfo scalar{};
    std::shared_ptr<assets::types::BitStorage> storage{};
    assets::types::BitAddress address{};
    Raw transport() const;
    assets::types::BitValue physical() const;
    void replaceBits(const assets::types::BitValue &bits);
    void attach(std::shared_ptr<assets::types::BitStorage> block, assets::types::BitAddress start);
    void validateBits() const;
    void setScalar(Raw next, ScalarInfo info);
    bool truth() const;
    Raw exportValue() const;
    Datum copy() const;
};

using Values = std::vector<Datum>;

struct Cell {
    Datum value{};
    bool constant{};
    void store(Datum next);
};

using Fields = std::vector<std::pair<std::string, std::string>>;

struct Function {
    std::string result{};
    Fields parameters{};
    Unit body{};
    VersionId origin{};
    std::string module{};
};

using Bindings = std::map<std::string, Location, std::less<>>;

struct ScopeData {
    std::set<std::string> publicNames{}, imported{};
    Bindings variables{};
    std::map<std::string, std::map<VersionId, Function>, std::less<>> functions{};
};

/**
 * @struct Store
 * @brief Program storage never belongs to a rule snapshot.
 */
struct Store {
    std::deque<ScopeData> scopes{1};
    std::vector<std::size_t> frames{0};
    std::map<VersionId, std::shared_ptr<const PreparedLanguage>> retained{};
    std::map<VersionId, std::unique_ptr<assets::memory::MemoryController>> memory{};
    std::set<std::string> loading{};
    std::map<std::string, ScopeData> modules{};
    std::string activeModule{};
    std::vector<std::set<std::string>> exports{};
    Location find(Text name) const;
    void bind(std::string name, Datum value, bool constant = false);
    std::optional<Function> lookup(Text name, VersionId id, const VersionHistory &history) const;
};

/**
 * @struct Scope
 * @brief Separate lifetime for a function's locals. The global scope stays visible.
 */
struct Scope {
    Store &data;
    bool frame{};
    explicit Scope(Store &data, bool frame = false);
    ~Scope();
    Scope(const Scope &) = delete;
};

/**
 * @brief A short-lived restoration guard, also used on exceptional exits.
 */
template <class T>
struct Guard {
    T &value;
    T previous;

    Guard(T &v, T next) : value{v}, previous{v} {
        value = std::move(next);
    }

    ~Guard() {
        value = std::move(previous);
    }

    Guard(const Guard &) = delete;
};

struct Returned {
    Datum value{};
};

struct Break {};

struct Continue {};

/**
 * @struct Machine
 * @brief Live interpreter state. Prepared revisions are shared, environments are not.
 */
struct Machine {
    std::shared_ptr<VersionHistory> history{};
    ProgramState program{};
    InterpretationTree tree{};
    VersionId active{};
    std::optional<InterpretationId> parent{};
    std::istream *input{&std::cin};
    std::ostream *output{&std::cout};
    std::map<std::string, std::shared_ptr<const source::Source>> modules{};
    std::size_t depth{}, loops{}, switches{};
    bool pendingMain{};
    std::map<std::pair<VersionId, std::string>, Expr> expressions{};
    std::map<std::pair<VersionId, std::string>, Type> revisions{};
    std::map<Type, ScalarInfo> scalarInfo{};
    std::shared_ptr<const PreparedLanguage> customRules{};
    std::unique_ptr<runtime::RuntimeContext> customRuntime{};
};

/**
 * @class Execution
 * @brief One execution facade per pinned unit. Children choose their own rules at entry.
 */
class Execution {
    Machine &machine;
    ProgramState &program;
    Store &store;
    const PreparedLanguage &pinned;
    const BuildContext &rules;
    const Engine &engine;
    runtime::RuntimeContext &runtime;
    VersionHistory &history;
    VersionId version{};

public:
    Execution(Machine &state, ProgramState &program, const PreparedLanguage &pinned, runtime::RuntimeContext &runtime);
    Datum sequence(Unit range);
    Datum enter(Unit unit);
    Datum invoke(Function function, const Values &args);
    Datum callName(const std::string &name, const Values &args, std::optional<VersionId> origin = {},
                   const Type *nativeResult = nullptr);

private:
    void require(const std::string &id) const;
    Datum statement(Unit unit);
    Datum block(Unit unit, bool scoped = true);
    Datum control(Unit unit, const std::string &action, Text tail);
    Datum selection(Unit unit, Text tail);
    Datum declaration(Unit unit, Text source, bool constant);
    Datum defineType(const std::string &action, Text tail);
    void importModule(const std::string &name);
    Datum exported(Unit unit, Text tail);
    std::string typeName(Text &input) const;
    bool known(Text name) const;
    Type type(std::string name, std::optional<VersionId> revision = {}) const;
    Datum make(std::string name, Raw value = {}) const;
    ScalarInfo scalar(const Type &target) const;
    Datum scalarValue(const Type &target, Raw value) const;
    std::optional<assets::types::BitValue> encoded(const Datum &value) const;
    Datum number(std::int64_t n, const Type &target) const;

    Datum integer(std::int64_t n) const {
        return number(n, type(rules.role(TypeRole::Integer)));
    }

    Datum boolean(bool b) const {
        return make(rules.role(TypeRole::Truth), Raw::boolean(b));
    }

    Datum string(std::string s) const {
        return make(rules.role(TypeRole::Text), Raw::string(std::move(s)));
    }

    Datum fromRaw(Raw value) const;
    assets::types::TypeId semanticId(const Type &target, VersionId revision) const;
    Datum convert(Datum value, const Type &target, bool explicitCast = false, std::optional<VersionId> origin = {});
    Datum fromBits(const Type &target, const std::string &pattern);
    std::optional<Datum> overload(const std::string &op, Values &args, VersionId revision,
                                  std::optional<Type> &resultType);
    Datum initialize(const Type &target, const std::optional<Datum> &init, std::size_t length = 0);
    Expr parse(Text input);

    Datum evaluate(Text input) {
        return evaluate(parse(input));
    }

    Datum evaluate(const Expr &expr);
    Datum binary(const std::string &op, Datum a, Datum b, std::optional<VersionId> origin = {});
    Datum write(Datum target, Datum value, bool historical = false);
    Datum call(const Expr &expr);
    Datum member(Datum object, const std::string &key);
    Datum method(Datum object, const std::string &key, const Values &args);
    Datum handle(std::string kind, VersionId id, std::string key = {}, bool live = false) const;
    Datum property(Datum object, const std::string &key);
    Datum readAny(const std::any &value) const;
    Datum strings(const std::vector<std::string> &values) const;
    void publish(const Handle &handle, VersionId id);
    Datum extend(Datum object, const std::string &method, const Values &args);
};

std::string bitString(const assets::types::BitValue &bits);

inline std::string qualified(const Type &type) {
    return "V" + std::to_string(type.introducedIn) + "::" + type.name;
}

inline Datum read(const Location &cell) {
    if (!cell) {
        throw std::runtime_error("Dangling or null reference");
    }
    // Scalar reads must survive later writes (including postfix increments).
    auto result{cell->value.storage && cell->value.fields.empty() ? cell->value.copy() : cell->value};
    result.place = cell;
    return result;
}

inline void arity(const Values &args, std::size_t expected) {
    if (args.size() != expected) {
        throw std::invalid_argument("Expected " + std::to_string(expected) + " argument(s)");
    }
}

inline std::string str(const Datum &value) {
    if (value.scalar.format != ScalarFormat::Text) {
        throw std::invalid_argument("Expected string");
    }
    return value.transport().toString();
}

inline void finish(Text rest) {
    if (!rest.empty()) {
        throw std::invalid_argument("Unexpected text " + std::string(rest.substr(0, 40)));
    }
}

inline Text terminated(Text s) {
    if (!s.ends_with(';')) {
        throw std::invalid_argument("Expected semicolon");
    }
    return clean(s.substr(0, s.size() - 1));
}

} // namespace qilarium::language::detail

namespace qilarium::language {

class ProgramState::State : public detail::Store {};

} // namespace qilarium::language
