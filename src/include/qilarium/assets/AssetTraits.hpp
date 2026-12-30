/**
 * @file AssetTraits.hpp
 * @brief Semantic traits shared by asset modules.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_ASSETTRAITS_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_ASSETTRAITS_HPP

/**
 * @brief Semantic traits shared by asset modules.
 *
 * These names belong to the asset layer rather than the engine. The engine
 * only stores and matches trait strings; it does not know what an expression,
 * statement, declaration, or other language-level asset concept means.
 */
namespace qilarium::assets::traits {

/**
 * @brief Marks AST nodes that can be evaluated as expressions.
 */
inline constexpr const char *Expression{"expr"};

/**
 * @brief Marks AST nodes that directly represent literal values.
 */
inline constexpr const char *Literal{"literal"};

} // namespace qilarium::assets::traits

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_ASSETTRAITS_HPP
