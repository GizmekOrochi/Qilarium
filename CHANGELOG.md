# Changelog

## 2.2.1

- Fixed a dangling reference in `CHECK_EQ` that caused the Windows Release build to fail the `s12` literal-role test. The test also checks that the resolver returned a value before reading its name.
- Restored the two-argument `LanguageBuilder::materialize` function pointer signature from 2.1.0. The three-argument overload still accepts a custom type qualifier.
- Added regression tests for temporary lifetimes, diagnostics, single evaluation and both factory signatures.
- Restored the documented geometry, scalar and encoding examples in the source tree.

## 2.2.0

- C++ and QLM now share factories for scalar types, packed and explicit layouts, codecs, aliases, literal suffixes, default roles, overloads and conversions.
- Ordered binary and prefix signatures bind after type installation. The interpreter uses `TypeController` for candidate selection, direct conversion costs, ambiguous overloads and promotion rules.
- Qualified types keep their revision. A pinned overload overrides its matching generic specialization. Earlier values retain their representation.
- Numeric and packed primitives use bit storage. Member references survive assignment, copies detach, and host code can exchange physical bits with `ProgramState::getBits` and `setBits`.
- Added user-defined encoders and decoders, explicit bitcasts, signed encodings, byte order, fixed point and checked binary32 rounding.
- Literal role changes and suffixes are visible to both the source interpreter and the C++ type resolver. Enums retain nominal identity. Pointer aliases use the same factory for `typedef` and reflective declarations.
- Added the importable [affine geometry module](examples/math.qlm), an [encoding example](examples/encoding.qlm), regression tests and an offline handbook example.

See the [type guide](doc/types-2.2.1.md) and [validation report](doc/release-validation.md) for executable ranges, compatibility and known limits.
