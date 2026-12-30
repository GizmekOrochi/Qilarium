/**
 * @file StandardPreprocessing.hpp
 * @brief Creates the standard preprocessing feature.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_SOURCE_STANDARDPREPROCESSING_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_SOURCE_STANDARDPREPROCESSING_HPP

#include "../EngineController.hpp"

namespace qilarium::source {

/**
 * @brief Creates the standard preprocessing feature.
 *
 * The feature installs `#define`, `#undef`, `#include`, `#import`, `#if`, `#ifdef`,
 * `#ifndef`, `#else` and `#endif`. Conditions are symbol-presence checks only. This
 * feature does not implement macro text substitution or C-style `#if` expressions.
 *
 * Pragma dispatch remains generic and language features can register their own
 * named hooks through EngineController::pragma().
 *
 * @return Engine feature containing the standard directive registrations.
 */
controllers::EngineFeature standardPreprocessing();

} // namespace qilarium::source

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_SOURCE_STANDARDPREPROCESSING_HPP
