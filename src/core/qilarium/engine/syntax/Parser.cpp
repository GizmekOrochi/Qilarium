#include "qilarium/engine/syntax/Parser.hpp"

#include <stdexcept>
#include <algorithm>
#include <climits>
#include <utility>

namespace qilarium::parser {

namespace {
[[noreturn]] void parseError(std::string code, std::string message, const token::Token &token) {
    throw diagnostics::DiagnosticException(
        {diagnostics::DiagnosticSeverity::Error, std::move(message), token.span, std::move(code)});
}
std::string category(const std::string &name) {
    return "\x1f" + name;
}
std::string category(const token::Token &t) {
    return category(t.kind == token::Kind::End ? "$end" : t.tag);
}
std::vector<std::string> dispatchKeys(const token::Token &t, const std::string &legacyKey) {
    std::vector<std::string> keys{category(t)};
    if (t.kind != token::Kind::Custom) {
        keys.push_back(legacyKey);
        if (t.syntaxText() != legacyKey)
            keys.push_back(t.syntaxText());
    }
    return keys;
}
std::string storageKey(const RuleKey &key) {
    if (const auto *kind = std::get_if<ids::TokenKind>(&key)) {
        if (kind->value.empty())
            throw std::runtime_error("Empty parser token category");
        return category(kind->value);
    }
    const auto &text = std::get<std::string>(key);
    // Keep spellings out of the internal namespace used by lexer categories.
    if (text.empty() || text.front() == '\x1f')
        throw std::runtime_error("Invalid parser spelling");
    return text;
}

// Existing AST extensions may deliberately use a spelling in both phases.
// All other rules reject ambiguous registrations.
bool allowsOverlap(const RuleKey &key, std::optional<std::type_index> type) {
    return type == typeid(ast::NodePtr) && std::holds_alternative<std::string>(key);
}

ValueParseFn withProgress(ValueParseFn fn, std::string domain, std::optional<std::type_index> type,
                          bool epsilon = false) {
    if (!fn)
        throw std::runtime_error("Empty parser callback in " + domain);
    return [fn = std::move(fn), domain = std::move(domain), epsilon,
            astAtEnd = type == typeid(ast::NodePtr)](ParserContext &c) -> ParseResult {
        const auto start = c.position();
        const auto token = c.cur();
        auto result = fn(c);
        if (result && c.position() == start && !epsilon && !(astAtEnd && c.end()))
            parseError("parser.no-progress", "Rule did not consume input in " + domain, token);
        return result;
    };
}

void precedenceCheck(int p) {
    if (p < 0 || p == INT_MAX)
        throw std::runtime_error("Invalid operator precedence");
}
void verify(const SemanticValue &v, const ParseDomain &d, const std::string &name, const token::Token &t) {
    if (!v.has_value() || std::type_index(v.type()) != d.resultType ||
        (v.type() == typeid(ast::NodePtr) && !std::any_cast<const ast::NodePtr &>(v)))
        parseError("parser.result-type",
                   "Invalid result in domain '" + name + "': expected " + d.resultType.name() + ", got " +
                       v.type().name(),
                   t);
}
} // namespace

ParserRegistry::ParserRegistry(registry::DuplicatePolicy duplicatePolicy)
    : domains_{}, duplicatePolicy_{duplicatePolicy} {
}

ParserRegistry::ParserRegistry(const ParserRegistry &other)
    : generatedRules_(other.generatedRules_), grammar_(other.grammar_), depthLimit_(other.depthLimit_),
      domains_(other.domains_), duplicatePolicy_(other.duplicatePolicy_) {
}

ParserRegistry &ParserRegistry::operator=(ParserRegistry other) {
    ensureMutable();
    using std::swap;
    swap(generatedRules_, other.generatedRules_);
    swap(grammar_, other.grammar_);
    swap(depthLimit_, other.depthLimit_);
    swap(domains_, other.domains_);
    swap(duplicatePolicy_, other.duplicatePolicy_);
    return *this;
}

void ParserRegistry::ensureNotGenerated(const std::string &domain, const std::string &key,
                                        GeneratedPhase phase) const {
    for (const auto &rule : generatedRules_) {
        if (rule.domain == domain && rule.key == key && rule.phase == phase)
            throw std::runtime_error("Rule belongs to declarative grammar: " + domain);
    }
}

void ParserRegistry::clearGeneratedRules() {
    ensureMutable();
    for (const auto &rule : generatedRules_) {
        auto &domain = domains_.at(rule.domain);
        switch (rule.phase) {
        case GeneratedPhase::Direct:
            domain.rules.erase(rule.key);
            domain.epsilon.erase(rule.key);
            break;
        case GeneratedPhase::Prefix:
            domain.prefixes.erase(rule.key);
            break;
        case GeneratedPhase::Infix:
            domain.infixes.erase(rule.key);
            break;
        case GeneratedPhase::Postfix:
            domain.postfixes.erase(rule.key);
            break;
        }
    }
    generatedRules_.clear();
}

void ParserRegistry::rememberGeneratedRule(std::string domain, std::string key, GeneratedPhase phase) {
    generatedRules_.push_back({std::move(domain), category(key), phase});
}

void ParserRegistry::ensureMutable() const {
    if (activeParses_)
        throw std::runtime_error("Mutation during parsing");
}

ParseDomain &ParserRegistry::domainFor(const std::string &name, ResultType type) {
    ensureMutable();
    if (name.empty() || type == typeid(void))
        throw std::runtime_error("Invalid domain declaration");
    if (!type) {
        const auto it = domains_.find(name);
        if (it == domains_.end() || !it->second.generic)
            throw std::runtime_error("Undeclared generic domain: " + name);
        return it->second;
    }
    auto [it, inserted] = domains_.try_emplace(name);
    auto &domain = it->second;
    if (inserted) {
        domain.resultType = *type;
        domain.generic = *type != typeid(ast::NodePtr);
    } else if (domain.resultType != *type) {
        throw std::runtime_error("Conflicting domain type: " + name);
    }
    return domain;
}

void ParserRegistry::declareDomain(std::string name, std::type_index type) {
    domainFor(name, type).generic = true;
}

registry::RegisterStatus ParserRegistry::installRule(const std::string &name, const RuleKey &input,
                                                      ValueParseFn fn, bool epsilon, ResultType type) {
    auto key = storageKey(input);
    auto checked = withProgress(std::move(fn), name, type, epsilon);
    auto &domain = domainFor(name, type);
    ensureNotGenerated(name, key, GeneratedPhase::Direct);
    if (!allowsOverlap(input, type) && domain.prefixes.contains(key))
        throw std::runtime_error("Direct/prefix collision");
    const auto status = registry::registerEntry(domain.rules, key, std::move(checked), duplicatePolicy_,
                                                "ParserRegistry::rule");
    if (status != registry::RegisterStatus::Ignored) {
        if (epsilon)
            domain.epsilon.insert(key);
        else
            domain.epsilon.erase(key);
    }
    return status;
}

registry::RegisterStatus ParserRegistry::installPrefix(const std::string &name, const RuleKey &input,
                                                        ValuePrefixFn fn, ResultType type) {
    auto key = storageKey(input);
    auto checked = withProgress(std::move(fn), name, type);
    auto &domain = domainFor(name, type);
    ensureNotGenerated(name, key, GeneratedPhase::Prefix);
    if (!allowsOverlap(input, type) && domain.rules.contains(key))
        throw std::runtime_error("Direct/prefix collision");
    return registry::registerEntry(domain.prefixes, std::move(key), std::move(checked), duplicatePolicy_,
                                   "ParserRegistry::prefix");
}

registry::RegisterStatus ParserRegistry::installPrefixFallback(const std::string &name, const RuleKey &input,
                                                                ValuePrefixFn fn, ResultType type) {
    auto key = storageKey(input);
    auto checked = withProgress(std::move(fn), name, type);
    domainFor(name, type).prefixFallbacks[std::move(key)].push_back(std::move(checked));
    return registry::RegisterStatus::Inserted;
}

registry::RegisterStatus ParserRegistry::installFallback(const std::string &name, ValueParseFn fn,
                                                          ResultType type) {
    auto checked = withProgress(std::move(fn), name, type);
    domainFor(name, type).fallbacks.push_back(std::move(checked));
    return registry::RegisterStatus::Inserted;
}

registry::RegisterStatus ParserRegistry::installInfix(const std::string &name, const RuleKey &input,
                                                       int precedence, Associativity assoc, ValueInfixFn fn,
                                                       ResultType type) {
    precedenceCheck(precedence);
    if (!fn || (assoc != Associativity::Left && assoc != Associativity::Right && assoc != Associativity::None))
        throw std::runtime_error("Invalid infix rule");
    auto key = storageKey(input);
    auto &domain = domainFor(name, type);
    ensureNotGenerated(name, key, GeneratedPhase::Infix);
    if (!allowsOverlap(input, type)) {
        if (domain.postfixes.contains(key))
            throw std::runtime_error("Infix/postfix collision");
        for (const auto &[other, rule] : domain.infixes)
            if (other != key && rule.precedence == precedence && rule.associativity != assoc)
                throw std::runtime_error("Mixed associativity");
    }
    return registry::registerEntry(domain.infixes, std::move(key), InfixRule{precedence, assoc, std::move(fn)},
                                   duplicatePolicy_, "ParserRegistry::infix");
}

registry::RegisterStatus ParserRegistry::installPostfix(const std::string &name, const RuleKey &input,
                                                         int precedence, ValuePostfixFn fn, ResultType type) {
    precedenceCheck(precedence);
    if (!fn)
        throw std::runtime_error("Empty postfix callback");
    auto key = storageKey(input);
    auto &domain = domainFor(name, type);
    ensureNotGenerated(name, key, GeneratedPhase::Postfix);
    if (!allowsOverlap(input, type) && domain.infixes.contains(key))
        throw std::runtime_error("Infix/postfix collision");
    return registry::registerEntry(domain.postfixes, std::move(key), PostfixRule{precedence, std::move(fn)},
                                   duplicatePolicy_, "ParserRegistry::postfix");
}

// Compatibility only. All validation and storage live in the installers above.
registry::RegisterStatus ParserRegistry::valueRule(std::string d, ids::TokenKind k, ValueParseFn fn,
                                                   bool epsilon) {
    return installRule(d, std::move(k), std::move(fn), epsilon);
}
registry::RegisterStatus ParserRegistry::valuePrefix(std::string d, ids::TokenKind k, ValuePrefixFn fn) {
    return installPrefix(d, std::move(k), std::move(fn));
}
registry::RegisterStatus ParserRegistry::valuePrefixFallback(std::string d, ids::TokenKind k,
                                                             ValuePrefixFn fn) {
    return installPrefixFallback(d, std::move(k), std::move(fn));
}
registry::RegisterStatus ParserRegistry::valueFallback(std::string d, ValueParseFn fn) {
    return installFallback(d, std::move(fn));
}
registry::RegisterStatus ParserRegistry::valueInfix(std::string d, ids::TokenKind k, int p, Associativity a,
                                                    ValueInfixFn fn) {
    return installInfix(d, std::move(k), p, a, std::move(fn));
}
registry::RegisterStatus ParserRegistry::valuePostfix(std::string d, ids::TokenKind k, int p,
                                                      ValuePostfixFn fn) {
    return installPostfix(d, std::move(k), p, std::move(fn));
}

bool ParserRegistry::hasEntry(const std::string &name) const {
    const auto it = domains_.find(name);
    if (it == domains_.end())
        return false;
    const auto &domain = it->second;
    return !domain.rules.empty() || !domain.prefixes.empty() ||
           !domain.prefixFallbacks.empty() || !domain.fallbacks.empty();
}

SemanticValue ParserRegistry::parseValue(ParserContext &c, const std::string &name, int min) const {
    if (&c.registry_ != this)
        parseError("parser.invalid-context", "Context belongs to a different registry", c.cur());
    if (min < 0)
        parseError("parser.invalid-precedence", "Negative binding power", c.cur());
    if (activeParses_ >= depthLimit_)
        parseError("parser.depth-limit", "Parser session depth limit exceeded", c.cur());
    ++activeParses_;
    struct Session {
        std::size_t &active;
        ~Session() {
            --active;
        }
    } session{activeParses_};
    auto it = domains_.find(name);
    if (it == domains_.end())
        parseError("parser.unknown-domain", "Unknown domain '" + name + "'", c.cur());
    auto frame = std::make_tuple(name, c.pos_, min);
    if (c.active_.size() >= depthLimit_)
        parseError("parser.depth-limit", "Parser depth limit exceeded", c.cur());
    if (std::any_of(c.active_.begin(), c.active_.end(), [&](const auto &active) {
            return std::get<0>(active) == name && std::get<1>(active) == c.pos_;
        }))
        parseError("parser.recursion", "Recursion without progress: " + name, c.cur());
    c.active_.push_back(frame);
    struct Pop {
        decltype(c.active_) &stack;
        ~Pop() {
            stack.pop_back();
        }
    } pop{c.active_};
    const auto &d = it->second;
    const auto start = c.pos_;
    const auto t = c.cur();
    const auto keys = dispatchKeys(t, tokenKey(t));
    auto accept = [&](ParseResult result) -> SemanticValue {
        if (!result)
            parseError("parser.rejected-rule", "Selected rule rejected in " + name, t);
        verify(*result, d, name, t);
        return std::move(*result);
    };
    try {
        for (const auto &k : keys) {
            auto rule = d.rules.find(k);
            if (rule != d.rules.end())
                return accept(rule->second(c));
        }
        if (auto v = parsePratt(c, name, d, min))
            return accept(std::move(v));
        for (const auto &fn : d.fallbacks) {
            if (auto v = fn(c))
                return accept(std::move(v));
            c.pos_ = start;
        }
    } catch (const diagnostics::DiagnosticException &) {
        throw;
    } catch (const std::bad_any_cast &) {
        parseError("parser.result-type", "Semantic type mismatch in " + name, t);
    } catch (const std::exception &e) {
        if (!d.generic)
            throw;
        parseError("parser.callback-error", "Callback in " + name + ": " + e.what(), t);
    } catch (...) {
        if (!d.generic)
            throw;
        parseError("parser.callback-error", "Unknown callback exception in " + name, t);
    }
    parseError("parser.no-rule", "No rule matched domain '" + name + "'", t);
}
ast::NodePtr ParserRegistry::parse(ParserContext &c, const std::string &d, int min) const {
    return semanticAs<ast::NodePtr>(parseValue(c, d, min));
}
ast::NodePtr ParserRegistry::parse(ParserContext &c, const ids::ParseDomain &d, int min) const {
    return parse(c, d.value, min);
}
ParseResult ParserRegistry::parsePratt(ParserContext &c, const std::string &name, const ParseDomain &d,
                                       int min) const {
    auto t = c.cur();
    const auto keys = dispatchKeys(t, tokenKey(t));
    auto start = c.pos_;
    ParseResult left;
    for (const auto &k : keys) {
        auto it = d.prefixFallbacks.find(k);
        if (it == d.prefixFallbacks.end())
            continue;
        for (const auto &fn : it->second) {
            left = fn(c);
            if (left)
                break;
            c.pos_ = start;
        }
        if (left)
            break;
    }
    if (!left)
        for (const auto &k : keys) {
            auto it = d.prefixes.find(k);
            if (it == d.prefixes.end())
                continue;
            left = it->second(c);
            if (!left)
                parseError("parser.rejected-rule", "Selected prefix rejected", t);
            break;
        }
    if (!left)
        return std::nullopt;
    verify(*left, d, name, t);
    std::unordered_set<int> nonassoc;
    while (!c.end()) {
        auto op = c.cur();
        auto k = category(op);
        auto post = d.postfixes.find(k);
        auto in = d.infixes.find(k);
        // A category-specific operator takes precedence over either historical
        // spelling rule. For legacy spelling collisions, retain postfix first.
        if (post == d.postfixes.end() && in == d.infixes.end() && op.kind != token::Kind::Custom) {
            post = d.postfixes.find(op.syntaxText());
            in = d.infixes.find(op.syntaxText());
        }
        if (post != d.postfixes.end() && post->second.precedence >= min) {
            c.advance();
            left = post->second.fn(c, std::move(*left), op);
            verify(*left, d, name, op);
            continue;
        }
        if (in == d.infixes.end() || in->second.precedence < min)
            break;
        const auto &rule = in->second;
        if (nonassoc.contains(rule.precedence))
            parseError("parser.non-associative", "Non-associative operator chain", op);
        if (rule.associativity == Associativity::None)
            nonassoc.insert(rule.precedence);
        c.advance();
        auto right = parseValue(c, name, rule.precedence + (rule.associativity != Associativity::Right));
        left = rule.fn(c, std::move(*left), op, std::move(right));
        verify(*left, d, name, op);
    }
    return left;
}

std::string ParserRegistry::tokenKey(const token::Token &token) {
    if (!token.tag.empty()) {
        return token.tag;
    }

    if (token.kind == token::Kind::Integer) {
        return "$int";
    }

    if (token.kind == token::Kind::Float) {
        return "$float";
    }

    if (token.kind == token::Kind::String) {
        return "$string";
    }

    if (token.kind == token::Kind::Identifier) {
        return "$identifier";
    }

    if (token.kind == token::Kind::Keyword) {
        return "$keyword";
    }

    if (token.kind == token::Kind::End) {
        return "$end";
    }

    return token.text;
}

ParserContext::ParserContext(std::vector<token::Token> tokens, const ParserRegistry &registry)
    : tokens_{std::move(tokens)}, pos_{}, registry_{registry} {
    for (std::size_t i = 0; i + 1 < tokens_.size(); ++i)
        if (tokens_[i].kind == token::Kind::End)
            parseError("parser.invalid-stream", "EOF before end of stream", tokens_[i]);
    for (const auto &token : tokens_) {
        if (token.kind < token::Kind::Identifier || token.kind > token::Kind::Custom)
            parseError("parser.invalid-stream", "Invalid token kind", token);
        if (token.kind != token::Kind::End && token.tag == "$end")
            parseError("parser.invalid-stream", "Reserved EOF category", token);
        if (token.kind == token::Kind::Custom && token.tag.empty())
            parseError("parser.invalid-stream", "Custom token without category", token);
        if (token.kind == token::Kind::End &&
            (!token.text.empty() || !token.rawText.empty() || !token.suffix.empty() ||
             (!token.tag.empty() && token.tag != "$end") || token.span.begin != token.span.end))
            parseError("parser.invalid-stream", "Malformed EOF", token);
    }
    if (tokens_.empty()) {
        tokens_.push_back({token::Kind::End, "", "", {}, 1, 1});
        return;
    }

    if (tokens_.back().kind != token::Kind::End) {
        const token::Token &last{tokens_.back()};

        auto end = last.span.end;
        tokens_.push_back({token::Kind::End, "", "", {end, end}, end.line, end.column});
    }
}

const token::Token &ParserContext::cur() const {
    return tokens_[pos_];
}

const token::Token &ParserContext::peek(std::size_t offset) const {
    if (offset >= tokens_.size() - pos_)
        return tokens_.back();
    const std::size_t index{pos_ + offset};

    if (index >= tokens_.size()) {
        return tokens_.back();
    }

    return tokens_[index];
}

bool ParserContext::end() const {
    return cur().kind == token::Kind::End;
}

bool ParserContext::check(const std::string &value) const {
    return cur().syntaxText() == value;
}

const token::Token &ParserContext::advance() {
    if (end()) {
        return cur();
    }

    const token::Token &current{tokens_[pos_]};
    ++pos_;
    return current;
}

const token::Token &ParserContext::consume(const std::string &value) {
    if (!check(value)) {
        parseError("parser.expected-token",
                   "ParserContext::consume: expected '" + value + "', got '" + cur().syntaxText() + "' at line " +
                       std::to_string(cur().line) + ", column " + std::to_string(cur().column),
                   cur());
    }

    return advance();
}

const token::Token &ParserContext::consumeKind(token::Kind kind) {
    if (cur().kind != kind) {
        parseError("parser.unexpected-token",
                   "ParserContext::consumeKind: unexpected token '" + cur().syntaxText() + "' at line " +
                       std::to_string(cur().line) + ", column " + std::to_string(cur().column),
                   cur());
    }

    return advance();
}

bool ParserContext::checkKind(const ids::TokenKind &k) const {
    return !k.value.empty() && (end() ? k.value == "$end" : cur().tag == k.value);
}
const token::Token &ParserContext::consumeKind(const ids::TokenKind &k) {
    if (!checkKind(k))
        parseError("parser.unexpected-token", "Expected category " + k.value, cur());
    return advance();
}
SemanticValue ParserContext::parseValue(const std::string &d, int min) {
    return registry_.parseValue(*this, d, min);
}
ast::NodePtr ParserContext::parse(const std::string &domain, int minPrecedence) {
    return registry_.parse(*this, domain, minPrecedence);
}

ast::NodePtr ParserContext::parse(const ids::ParseDomain &domain, int minPrecedence) {
    return parse(domain.value, minPrecedence);
}

Parser::Parser(const ParserRegistry &registry, std::string startDomain)
    : registry_{registry}, startDomain_{std::move(startDomain)} {
    if (startDomain_.empty()) {
        throw std::runtime_error("Parser::Parser: start domain cannot be empty");
    }
}

Parser::Parser(const ParserRegistry &registry, const ids::ParseDomain &startDomain)
    : Parser{registry, startDomain.value} {
}

SemanticValue Parser::parseValue(std::vector<token::Token> tokens) const {
    ParserContext context{std::move(tokens), registry_};
    SemanticValue root{context.parseValue(startDomain_)};

    if (!context.end()) {
        parseError("parser.trailing-token",
                   "Parser::parse: unexpected token '" + context.cur().syntaxText() + "' after complete parse",
                   context.cur());
    }

    return root;
}

SemanticValue Parser::parsePartialValue(std::vector<token::Token> tokens) const {
    ParserContext context{std::move(tokens), registry_};

    return context.parseValue(startDomain_);
}

ast::NodePtr Parser::parse(std::vector<token::Token> tokens) const {
    return semanticAs<ast::NodePtr>(parseValue(std::move(tokens)));
}
ast::NodePtr Parser::parsePartial(std::vector<token::Token> tokens) const {
    return semanticAs<ast::NodePtr>(parsePartialValue(std::move(tokens)));
}

} // namespace qilarium::parser
