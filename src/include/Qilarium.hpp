/**
 * @file Qilarium.hpp
 * @brief Umbrella header for applications embedding the Qilarium language and engine.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_HPP
#define QILARIUM_PUBLIC_QILARIUM_HPP

// Qilarium intentionally exposes one public umbrella header. Individual qilarium/...
// headers remain available internally and for advanced builds.

#include "qilarium/Version.hpp"

// Engine foundations
#include "qilarium/engine/foundation/Diagnostic.hpp"
#include "qilarium/engine/foundation/Ids.hpp"
#include "qilarium/engine/foundation/Metadata.hpp"
#include "qilarium/engine/foundation/Reflectable.hpp"
#include "qilarium/engine/foundation/registry/Registry.hpp"
#include "qilarium/engine/foundation/registry/RegistryHelpers.hpp"

// Source pipeline
#include "qilarium/engine/source/Source.hpp"
#include "qilarium/engine/source/SourceController.hpp"
#include "qilarium/engine/source/Preprocessor.hpp"
#include "qilarium/engine/source/PreprocessorController.hpp"
#include "qilarium/engine/source/StandardPreprocessing.hpp"

// Syntax
#include "qilarium/engine/syntax/Token.hpp"
#include "qilarium/engine/syntax/Lexer.hpp"
#include "qilarium/engine/syntax/Node.hpp"
#include "qilarium/engine/syntax/Parser.hpp"

// Semantics and language control flow
#include "qilarium/engine/semantics/Symbols.hpp"
#include "qilarium/engine/controlflow/ControlFlow.hpp"

// Core engine: language-agnostic pipeline primitives.
#include "qilarium/engine/EngineController.hpp"

// Optional runtime execution infrastructure
#include "qilarium/engine/execution/Runtime.hpp"
// Reusable asset foundations
#include "qilarium/assets/AssetTraits.hpp"

// Type/layout/storage assets
#include "qilarium/assets/types/model/Type.hpp"
#include "qilarium/assets/types/model/Capabilities.hpp"
#include "qilarium/assets/types/model/Storage.hpp"
#include "qilarium/assets/types/semantics/TypeSemantics.hpp"
#include "qilarium/assets/types/TypeController.hpp"
#include "qilarium/assets/types/LayoutController.hpp"
#include "qilarium/assets/types/StorageController.hpp"
#include "qilarium/assets/types/aggregate/StructType.hpp"

// Memory assets
#include "qilarium/assets/memory/MemoryContext.hpp"
#include "qilarium/assets/memory/model/Memory.hpp"
#include "qilarium/assets/memory/access/BitAccess.hpp"
#include "qilarium/assets/memory/allocation/AllocationStrategy.hpp"
#include "qilarium/assets/memory/behavior/MemoryCapabilities.hpp"
#include "qilarium/assets/memory/behavior/MemoryOperations.hpp"
#include "qilarium/assets/memory/MemoryController.hpp"

// Atomic language assets
#include "qilarium/assets/atomic/AtomicIds.hpp"
#include "qilarium/assets/atomic/AtomicPattern.hpp"
#include "qilarium/assets/atomic/LiteralFeature.hpp"
#include "qilarium/assets/atomic/OperationFeature.hpp"
#include "qilarium/assets/atomic/AtomicController.hpp"
#include "qilarium/assets/atomic/literals/LiteralParsing.hpp"
#include "qilarium/assets/atomic/literals/BooleanLiteralAtomic.hpp"
#include "qilarium/assets/atomic/literals/FloatLiteralAtomic.hpp"
#include "qilarium/assets/atomic/literals/IntegerLiteralAtomic.hpp"
#include "qilarium/assets/atomic/literals/StringLiteralAtomic.hpp"
#include "qilarium/assets/atomic/operations/ComparisonOperations.hpp"
#include "qilarium/assets/atomic/operations/IntegerArithmetic.hpp"
#include "qilarium/assets/atomic/operations/LogicalOperations.hpp"
#include "qilarium/assets/atomic/operations/NumericOperations.hpp"

// Essentials language assets
#include "qilarium/assets/essentials/EssentialTraits.hpp"
#include "qilarium/assets/essentials/EssentialFeature.hpp"
#include "qilarium/assets/essentials/EssentialsController.hpp"
#include "qilarium/assets/essentials/helpers/ParsingHelpers.hpp"
#include "qilarium/assets/essentials/helpers/SchemaHelpers.hpp"
#include "qilarium/assets/essentials/scopes/ScopedBlocks.hpp"
#include "qilarium/assets/essentials/variables/ExpressionStatements.hpp"
#include "qilarium/assets/essentials/variables/Variables.hpp"
#include "qilarium/assets/essentials/controlflow/ForLoops.hpp"
#include "qilarium/assets/essentials/controlflow/IfStatements.hpp"
#include "qilarium/assets/essentials/controlflow/WhileLoops.hpp"
#include "qilarium/assets/essentials/functions/FunctionRegistry.hpp"
#include "qilarium/assets/essentials/functions/Functions.hpp"
#include "qilarium/assets/essentials/functions/FunctionMain.hpp"
#include "qilarium/assets/essentials/functions/ReturnStatements.hpp"

#include "qilarium/engine/syntax/Grammar.hpp"

// Versioned language and optional C-like feature factories
#include "qilarium/language/Language.hpp"
#include "qilarium/language/Features.hpp"
#include "qilarium/language/versioning/DependencyGraph.hpp"
#include "qilarium/language/interpretation/Inspection.hpp"
#include "qilarium/language/packaging/EmbeddedProgram.hpp"

#endif // QILARIUM_PUBLIC_QILARIUM_HPP
