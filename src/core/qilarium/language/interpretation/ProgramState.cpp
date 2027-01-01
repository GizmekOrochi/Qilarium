/**
 * @file ProgramState.cpp
 * @brief Ownership of aggregate values, checked references and lexical environments.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

#include <algorithm>
#include <bit>
#include <cmath>

namespace qilarium::language::detail {

void Datum::setScalar(Raw next, ScalarInfo info) {
    using assets::types::BitValue;
    using assets::types::IntegerEncoding;
    std::optional<BitValue> encoded{};
    if (info.integral()) {
        const auto n{next.asInt64()};
        if (info.format == ScalarFormat::Unsigned) {
            if (n < 0 || !info.bits || info.bits > 63 ||
                static_cast<std::uint64_t>(n) >= (std::uint64_t{1} << info.bits)) {
                throw std::overflow_error("Integer overflow for " + qualified(type));
            }
        } else if (info.bits && info.bits < 64) {
            const auto high{std::int64_t{1} << (info.bits - 1)};
            if (n < -high || n >= high) {
                throw std::overflow_error("Integer overflow for " + qualified(type));
            }
        }
        if (info.bits) {
            auto word{static_cast<std::uint64_t>(n)};
            if (info.encoding == IntegerEncoding::SignMagnitude || info.encoding == IntegerEncoding::OnesComplement) {
                if (info.bits > 64) {
                    throw std::invalid_argument("Signed encoding supports at most 64 bits");
                }
                const auto sign{std::uint64_t{1} << (info.bits - 1)};
                if (n < 0) {
                    const auto magnitude{std::uint64_t{0} - word};
                    if (magnitude >= sign) {
                        throw std::overflow_error("Integer overflow for " + qualified(type));
                    }
                    word = info.encoding == IntegerEncoding::SignMagnitude ? sign | magnitude : ~magnitude;
                }
            }
            if (info.bits < 64) {
                word &= (std::uint64_t{1} << info.bits) - 1;
            }
            encoded = BitValue::fromUnsigned(word, std::min<std::size_t>(info.bits, 64));
            if (info.bits > 64) {
                BitValue wide{info.bits};
                wide.insert(0, *encoded);
                encoded = std::move(wide);
            }
            for (std::size_t i{64}; n < 0 && i < info.bits; ++i) {
                encoded->setBit(i, true);
            }
        }
    } else if (info.format == ScalarFormat::Floating) {
        auto n{next.asFloat()};
        if (info.bits == 32) {
            auto rounded{static_cast<float>(n)};
            encoded = BitValue::fromUnsigned(std::bit_cast<std::uint32_t>(rounded), 32);
            n = rounded;
        } else if (info.bits == 64) {
            encoded = BitValue::fromUnsigned(std::bit_cast<std::uint64_t>(n), 64);
        } else {
            throw std::invalid_argument("Unsupported floating representation");
        }
        if (!std::isfinite(n)) {
            throw std::overflow_error("Floating point overflow");
        }
    } else if (info.format == ScalarFormat::Fixed) {
        if (!info.bits || info.bits > 53 || info.fractionalBits >= info.bits) {
            throw std::invalid_argument("Unsupported fixed-point representation");
        }
        auto scaled{std::round(std::ldexp(next.asFloat(), static_cast<int>(info.fractionalBits)))};
        auto high{std::ldexp(1.0, static_cast<int>(info.bits - 1))};
        if (!std::isfinite(scaled) || scaled < -high || scaled >= high) {
            throw std::overflow_error("Fixed-point overflow for " + qualified(type));
        }
        auto word{static_cast<std::uint64_t>(static_cast<std::int64_t>(scaled)) &
                  ((std::uint64_t{1} << info.bits) - 1)};
        encoded = BitValue::fromUnsigned(word, info.bits);
    } else if (info.format == ScalarFormat::Boolean) {
        encoded = BitValue{info.bits};
        if (info.bits) {
            encoded->setBit(0, next.asBool());
        }
    }
    scalar = std::move(info);
    address = {};
    if (!encoded) {
        managed = std::move(next);
        storage.reset();
        return;
    }
    storage = std::make_shared<assets::types::BitStorage>(scalar.bits);
    if (scalar.customStorage) {
        scalar.customStorage->rules().storage().store(assets::types::TypeId{type.definition}, *storage, address, *encoded);
    } else {
        storage->storeBits(address, *encoded);
    }
}

bool Datum::truth() const {
    if (type.kind == TypeKind::Pointer) {
        return !target.expired();
    }
    if (storage && scalar.format == ScalarFormat::Opaque) {
        throw std::invalid_argument("No truth conversion for " + type.name);
    }
    return transport().truthy();
}

Raw Datum::exportValue() const {
    if (type.kind == TypeKind::Array || type.kind == TypeKind::List) {
        runtime::Array items{};
        items.reserve(fields.size());
        for (auto &item : fields) {
            items.push_back(item.second->value.exportValue());
        }
        return Raw{std::move(items)};
    }
    if (!fields.empty()) {
        runtime::Object properties{};
        for (auto &[name, field] : fields) {
            properties.emplace(name, field->value.exportValue());
        }
        return Raw{std::move(properties)};
    }
    return transport();
}

Datum Datum::copy() const {
    auto result{*this};
    result.place.reset();
    if (result.meta.kind == "property") {
        result.meta = {};
    }
    if (storage) {
        auto block{std::make_shared<assets::types::BitStorage>(scalar.bits)};
        block->storeBits({}, physical());
        result.attach(std::move(block), {});
    } else {
        for (auto &[name, cell] : result.fields) {
            cell = std::make_shared<Cell>(cell->value.copy());
        }
    }
    return result;
}

void Cell::store(Datum next) {
    if (constant) {
        throw std::invalid_argument("Cannot write to a constant");
    }
    if (value.type != next.type || value.fields.size() != next.fields.size()) {
        throw std::invalid_argument("Incompatible assignment");
    }
    if (value.storage) {
        // Copy the entire representation, including padding. Existing field addresses stay valid.
        value.storage->storeBits(value.address, next.physical());
    } else if (value.fields.empty()) {
        next.place.reset();
        if (next.meta.kind == "property") {
            next.meta = {};
        }
        value = std::move(next);
    } else {
        // Preserve addresses of subobjects on assignment.
        auto snapshot{next.copy()};
        for (std::size_t i{}; i < value.fields.size(); ++i) {
            value.fields[i].second->store(std::move(snapshot.fields[i].second->value));
        }
    }
}

Location Store::find(Text name) const {
    for (auto i{scopes.size()}; i > 0; --i) {
        if (i - 1 < frames.back()) {
            i = 1;
        }
        if (i == 1 && !activeModule.empty()) {
            auto &captured{modules.at(activeModule).variables};
            if (auto it{captured.find(name)}; it != captured.end()) {
                return it->second;
            }
        }
        auto &vars{scopes[i - 1].variables};
        auto it{vars.find(name)};
        if (it != vars.end()) {
            return it->second;
        }
    }
    return {};
}

namespace {

void freeze(Cell &value) {
    value.constant = true;
    for (auto &part : value.value.fields) {
        freeze(*part.second);
    }
}

} // namespace

void Store::bind(std::string name, Datum value, bool constant) {
    auto cell{std::make_shared<Cell>(value.copy())};
    if (constant) {
        freeze(*cell);
    }
    if (!scopes.back().variables.emplace(name, std::move(cell)).second) {
        throw std::invalid_argument("Duplicate variable " + name);
    }
}

std::optional<Function> Store::lookup(Text name, VersionId id, const VersionHistory &history) const {
    for (auto i{scopes.size()}; i > 0; --i) {
        if (i - 1 < frames.back()) {
            i = 1;
        }
        auto &funcs{
            i == 1 && !activeModule.empty() && modules.at(activeModule).functions.contains(name)
                ? modules.at(activeModule).functions
                : scopes[i - 1].functions};
        auto found{funcs.find(name)};
        if (found == funcs.end()) {
            continue;
        }
        std::set<VersionId> pending{id}, seen{};
        while (!pending.empty()) {
            auto current{*pending.rbegin()};
            pending.erase(current);
            if (!seen.insert(current).second) {
                continue;
            }
            if (auto fn{found->second.find(current)}; fn != found->second.end()) {
                return fn->second;
            }
            auto &parents{history.get(current).parents};
            pending.insert(parents.begin(), parents.end());
        }
    }
    return {};
}

Scope::Scope(Store &data, bool frame) : data{data}, frame{frame} {
    data.scopes.emplace_back();
    if (frame) {
        data.frames.push_back(data.scopes.size() - 1);
    }
}

Scope::~Scope() {
    if (frame) {
        data.frames.pop_back();
    }
    data.scopes.pop_back();
}

} // namespace qilarium::language::detail

namespace qilarium::language {

ProgramState::ProgramState() : state_{std::make_unique<State>()} {}

ProgramState::~ProgramState() = default;

void ProgramState::pushScope() {
    state_->scopes.emplace_back();
}

void ProgramState::popScope() {
    if (state_->scopes.size() <= state_->frames.back() + 1) {
        throw std::logic_error("Cannot pop the root scope");
    }
    state_->scopes.pop_back();
}

void ProgramState::retain(std::shared_ptr<const PreparedLanguage> revision) {
    if (!revision) {
        throw std::invalid_argument("Cannot retain null rules");
    }
    auto [it, inserted]{state_->retained.emplace(revision->version(), revision)};
    if (!inserted && it->second != revision) {
        throw std::invalid_argument("Conflicting rule sets");
    }
}

assets::memory::MemoryController &ProgramState::memory(std::shared_ptr<const PreparedLanguage> revision) {
    retain(revision);
    auto &controller{state_->memory[revision->version()]};
    auto &rules{revision->rules()};
    if (!controller) {
        controller =
            std::make_unique<assets::memory::MemoryController>(rules.types(), rules.layouts(), rules.storage());
    }
    return *controller;
}

runtime::Value ProgramState::get(std::string_view name) const {
    return detail::read(state_->find(name)).exportValue();
}

TypeRevision ProgramState::typeOf(std::string_view name) const {
    return detail::read(state_->find(name)).type;
}

assets::types::BitValue ProgramState::getBits(std::string_view name) const {
    return detail::read(state_->find(name)).physical();
}

void ProgramState::setBits(std::string_view name, const assets::types::BitValue &bits) {
    auto cell{state_->find(name)};
    auto value{detail::read(cell).copy()};
    value.replaceBits(bits);
    cell->store(std::move(value));
}

void ProgramState::set(std::string_view name, runtime::Value value) {
    auto cell{state_->find(name)};
    auto next{detail::read(cell)};
    if (!next.scalar.numeric() && next.scalar.format != features::ScalarFormat::Text) {
        throw std::invalid_argument("Host assignment requires matching scalar storage");
    }
    if (!next.scalar.integral() && next.transport().data().index() != value.data().index()) {
        throw std::invalid_argument("Host assignment requires matching scalar storage");
    }
    next.setScalar(std::move(value), next.scalar);
    cell->store(std::move(next));
}

} // namespace qilarium::language
