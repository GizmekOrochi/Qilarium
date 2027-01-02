# Extensible types in Qilarium 2.2.1

A QLM declaration installs a language feature. The same C++ factory is
available to embedders. A new snapshot installs the types, binds the
signatures and validates the registry before publication. A failing
installer leaves the active revision unchanged.

## Try the geometry module

Run `qilarium run examples/affine.qlm` from the repository root.
With the GNU Make build, use `./bin/novac run examples/affine.qlm`.

[math.qlm](../examples/math.qlm) installs four distinct primitives.
An importing program can use them directly.

```qlm
import "math.qlm";
Point2 a = {2, 3};
Vector2 step = {4, -1};
Point2 b = a + step;
Vector2 travel = b - a;
print(b.x, b.y, travel.x, travel.y);
```

| Left | Operation | Right | Result |
| --- | --- | --- | --- |
| Vector | + or − | Vector | Vector |
| Point | + or − | Vector | Point |
| Vector | + | Point | Point |
| Point | − | Point | Vector |

Each row applies separately in two and three dimensions. There is no
overload for adding two points, subtracting a point from a vector or
mixing dimensions. The functions take copies and iterate with `len`
and `[]`. Generic signatures track the active coordinate type. In the
example, changing `float.size` from 8 to 4 changes the size of a new
`Point3` from 24 to 12 bytes. Existing points keep their original layout.

## Scalar declarations and default roles

```qlm
language.types.primitive("uint24", 24, 8, "unsigned");
language.types.literal("_u24", "uint24", "int");
uint24 a = 10000000_u24;
uint24 b = 2000000_u24;
uint24 c = a + b;
print(c, sizeof(c), reflect(c).bits);
```

The first four arguments give the name, width in bits, alignment in bits
and representation. The optional fifth argument gives the fractional
width and defaults to zero. A sixth argument selects `native`, `little`
or `big` byte order. Explicit byte order requires a whole-byte numeric
representation. Offsets and widths are measured in bits. `sizeof` counts
bytes, rounded up.

| Representation | Executable semantics |
| --- | --- |
| `signed` | Checked two’s-complement arithmetic within the signed 64-bit domain. Wider layouts sign-extend the value. |
| `ones-complement`, `sign-magnitude` | Symmetric range up to 64 bits. Both zero encodings read as zero. |
| `unsigned` | Nonnegative values, widths 1–63. |
| `float` | Binary32 or binary64. Each result rounds to the target width. |
| `fixed` | Signed fixed point up to 53 bits. Rounding ties go away from zero. |
| `char` | Signed character value. |
| `bool` | Boolean with zero padding above the low bit. |
| `text` | Managed string. |
| `opaque` | Uninterpreted bits. Use `fromBits`, a codec or a typed handler. |

A literal suffix starts with an underscore. The token categories are
`int`, `float` and `string`. Each binding is checked against the target
format. Suffixes select their target independently of the default roles.

```qlm
language.types.primitive("s12", 12, 1, "signed");
language.types.role("integer", "s12");
auto n = 20 + 22;
print(reflect(n).type, n);
language.types.role("integer", "int");
```

The roles `integer`, `real`, `truth`, `character` and `text` select
compatible defaults for literals and language-produced values. Named
declarations keep their type. The integer role requires a signed integer.
The real role accepts binary floating point and fixed point.

Mixed integral arithmetic prefers the left signed or unsigned type, then
the right, then the integer role. A real operand takes precedence over
integral operands. Floating point takes precedence over fixed point.
Matching real formats use the wider operand. Arithmetic checks the result
against its target. See [scalars.qlm](../examples/scalars.qlm).

## Physical storage

```qlm
language.types.primitive("u5", 5, 1, "unsigned");
language.types.packed("Pair", "u5", "x", "y");
Pair a = {3, 5};
Pair b = a;
b[1] += 1;
print(sizeof(a), reflect(a).bits, reflect(b).bits);
```

The result is `2 0010100011 0011000011`. Each primitive owns a block
of bits. Nested components address slices of that block. Copying a
value detaches its block. Assignment into an existing block preserves
pointers to its fields and copies padding as well. A host storage
capability takes precedence over the default byte-order policy.

```qlm
language.types.primitive("Tag", 4, 1, "unsigned");
language.types.primitive("Level", 3, 1, "unsigned");
language.types.layout("Sample", 8, 8, "tag", "Tag", 0, "data", "Level", 5);
Sample raw = language.types.Sample.fromBits("00100011");
print(raw.tag, raw.data);
```

Each field triple supplies its name, type and offset. Offset zero is the
least significant bit of the physical block. Bit strings show the highest
bit first. The sample reserves bit 4 for padding. The installer rejects
overlap and out-of-bounds fields. The maximum layout width is 1,048,576
bits and a packed declaration may have up to 1,024 fields.

`language.types.codec(name, bits, alignment, source, encode, decode)`
creates a primitive with a user-defined encoding. Encoding accepts a
source value and must return a binary string of exactly the declared
width. Decoding takes that string and returns the declared source type.
Encoding is implicit. Decoding uses an explicit cast. See the executable
[Gray code example](../examples/encoding.qlm).

Raw construction and host writes validate width and supported scalar
invariants. They bypass user encoders. Codecs that reserve bit patterns
must handle these patterns when decoding.

## Conversions and ordered operators

```qlm
language.operators.add("+", "Point2", "Vector2", "Point2", qvAdd);
language.operators.addGeneric("-", "Point2", "Point2", "Vector2", qvDelta2);
```

`add` pins the named revisions. The legacy four-argument form infers the
result when calling the handler. With an explicit result, the runtime
checks its nominal identity. `addGeneric` follows active revisions and
requires a result. A pinned overload overrides its matching specialization.
Prefix `+`, `-`, `~` and `!` use `addUnary` and `addGenericUnary`.

`language.conversions.add(source, destination, handler, mode, rank)`
registers a single directed edge. A numeric edge may omit the handler.
Use `""` as the handler to specify the remaining arguments for a numeric
edge. The defaults are `"implicit"` and rank 1. `"explicit"` requires a
cast. `addGeneric` follows the current nominal types.
`language.conversions.bitcast(source, destination)` permits an explicit
reinterpretation of equal-width physical representations.

1. Typed candidates compete by total conversion rank. Exact matches cost
   zero. Each other operand requires one registered implicit conversion.
2. Equal-cost winners are ambiguous. Resolution finishes before any
   conversion handler runs. The resolver never chains edges.
3. If no signature matches, the default operator handler and scalar rules
   provide the next choices. Mixed revisions of the same name require an
   overload or a direct edge. Equal-cost conversion directions are ambiguous.

Ordinary numeric assignments and casts use the contextual conversion
policy. They do not silently make every numeric overload viable.

## Host API and implementation map

```cpp
#include <qilarium/language/Features.hpp>
#include <qilarium/language/definition/LanguageBuilder.hpp>

using namespace qilarium::language;
LanguageBuilder builder;
builder.add(features::primitiveFeature("u5", 5, 1, "unsigned"));
builder.add(features::packedPrimitiveFeature("Pair", "u5", {"x", "y"}));
auto prepared = LanguageBuilder::materialize(0, builder.build());
```

The two-argument overload uses the root qualifier. Pass a third argument
of type `const QualifyType &` to resolve type names during signature binding.
When storing the address of the function, specify which overload to use.

```cpp
using Factory = std::shared_ptr<const PreparedLanguage> (*)(VersionId, const LanguageDefinition &);
Factory prepare = &LanguageBuilder::materialize;
auto root = prepare(0, builder.build());
```

| Operation | Shared entry point |
| --- | --- |
| Numeric, packed, positioned and encoded types | `primitiveFeature`, `packedPrimitiveFeature`, `layoutPrimitiveFeature`, `codecPrimitiveFeature` |
| Default roles, literal suffixes and aliases | `scalarRoleFeature`, `literalSuffixFeature`, `typeAliasFeature` |
| Signatures and conversion edges | `operatorFeature`, `conversionFeature` |
| Resolve an operator | `BuildContext::operation` and `TypeController::resolveOperationDetailed` |
| Resolve a cast or assignment | `TypeController::resolveConversion`. `findConversion` queries only registered edges. |
| Inspect or replace physical bits | `ProgramState::getBits` and `setBits` |
| Inspect identity | `ProgramState::typeOf`, `reflect(x).type` and `reflect(x).revision` |

Host signatures attach `features::Handler` to the signature extension
set. The handler name can refer to a QLM function or a registered native
function. A typed native result is checked against the declared scalar
representation. An inferred result is determined by execution. The
registry uses the first operand as its provisional result in this case.
Specify the return type when static consumers require an exact result.

The type asset remains independent of the interpreter and version history.
An active type uses its canonical registry key. A historical type referenced
by a signature uses its qualified identity, such as `V0::int`. Layout and
storage are always obtained from the type’s own snapshot. See the
[validation notes and remaining limits](release-validation.md).
