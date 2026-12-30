/**
 * @file StandardLanguage.cpp
 * @brief The only place selecting all standard language contributions.
 */
#include <qilarium/language/Features.hpp>
#include <qilarium/language/definition/LanguageBuilder.hpp>
#include <qilarium/language/standard/StandardLanguage.hpp>

namespace qilarium::language {

LanguageDefinition standardLanguage() {
    LanguageBuilder language{};
    language.add(features::breakFeature());
    language.add(features::continueFeature());
    language.add(features::doWhileFeature());
    language.add(features::forFeature());
    language.add(features::ifFeature());
    language.add(features::switchFeature());
    language.add(features::whileFeature());
    language.add(features::callFeature());
    language.add(features::functionFeature());
    language.add(features::returnFeature());
    language.add(features::booleanLiteralFeature());
    language.add(features::characterLiteralFeature());
    language.add(features::floatLiteralFeature());
    language.add(features::integerLiteralFeature());
    language.add(features::nullLiteralFeature());
    language.add(features::stringLiteralFeature());
    language.add(features::conversionDefinitionFeature());
    language.add(features::featureAccessFeature());
    language.add(features::featureDefinitionFeature());
    language.add(features::historicalAccessFeature());
    language.add(features::interpretFeature());
    language.add(features::languageAccessFeature());
    language.add(features::syntaxDefinitionFeature());
    language.add(features::exportFeature());
    language.add(features::importFeature());
    language.add(features::addressFeature());
    language.add(features::arithmeticFeature());
    language.add(features::assignmentFeature());
    language.add(features::bitwiseFeature());
    language.add(features::castFeature());
    language.add(features::comparisonFeature());
    language.add(features::conditionalFeature());
    language.add(features::incrementFeature());
    language.add(features::indexFeature());
    language.add(features::logicalFeature());
    language.add(features::memberAccessFeature());
    language.add(features::getFeature());
    language.add(features::propertyAccessFeature());
    language.add(features::reflectFeature());
    language.add(features::setFeature());
    language.add(features::arrayFeature());
    language.add(features::booleanFeature());
    language.add(features::characterFeature());
    language.add(features::enumFeature());
    language.add(features::floatFeature());
    language.add(features::functionTypeFeature());
    language.add(features::integerFeature());
    language.add(features::nativeHandleFeature());
    language.add(features::pointerFeature());
    language.add(features::stringFeature());
    language.add(features::structFeature());
    language.add(features::typeAliasFeature());
    language.add(features::voidFeature());
    language.add(features::constantFeature());
    language.add(features::scopeFeature());
    language.add(features::variableFeature());
    auto result{language.build()};
    result.standard_ = true;
    return result;
}

} // namespace qilarium::language
