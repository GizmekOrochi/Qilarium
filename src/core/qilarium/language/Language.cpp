/**
 * @file Language.cpp
 * @brief Independent branch heads and interpreters sharing immutable versions.
 */
#include <qilarium/language/Language.hpp>

namespace qilarium::language {

Language::Language(LanguageDefinition definition)
    : history_{std::make_shared<VersionHistory>(std::move(definition))}, head_{history_->root()} {}

VersionHistory &Language::history() noexcept {
    return *history_;
}

VersionId Language::head() const noexcept {
    return head_;
}

void Language::activate(VersionId id) {
    history_->get(id);
    head_ = id;
}

Language Language::fork() const {
    return *this;
}

std::unique_ptr<Interpreter> Language::interpreter() {
    auto result{std::make_unique<Interpreter>(history_)};
    result->activate(head_);
    return result;
}

} // namespace qilarium::language
