# LIMBO syntax frontend

Version 0.10.0. [Русская версия](README.ru.md).

The readable [limbo.atg](limbo.atg) is the authoritative scanner/parser input.
The grammar includes [declarations](declarations.atg), [statements](statements.atg),
[expressions](expressions.atg) and [type references](types.atg).
It targets the C backend of [bhgv/coco-r-C](https://github.com/bhgv/coco-r-C).
The embedded predicates are C99; the executable and generated code are built as
C99 with extensions disabled. This is a syntax recognizer, not yet a complete
compiler: the optional declaration/signature passes provide a first parameter-binding
check, but there is no complete typed AST, type checker, Dis backend or SWF writer.
Optional [owned concrete production trees](TREE.md) are now available through C99
and the separate `limbo_tree` inspector. The external C-host/C-output generator
of [coco-r-limbo](https://github.com/bhgv/coco-r-limbo) is also tested.

## Build and detach

Provide an already-built external C generator and its matching `frames/` directory.
Root builds can build the selected owned generator under tools/coco-r-C;
detached frontend builds still take explicit generator/frame paths. Run from
this frontend directory:

```sh
cmake -S . -B build \
  -DCOCOR_ROOT=/absolute/path/to/coco-r-C \
  -DCOCOR_EXECUTABLE=/absolute/path/to/coco-r-C/cocor
cmake --build build
ctest --test-dir build --output-on-failure
./build/limbo_parse /path/to/source
```

The executable needs no generator at runtime. Python 3 is required only for tests;
use `-DBUILD_TESTING=OFF` for a build without it. CMake 3.16+ and a C99 compiler are
required. Windows multi-configuration builds place the executable in the selected
configuration directory (for example `build/Debug`). Windows was not run here.
A compiler-wide optional build is in [../../CMakeLists.txt](../../CMakeLists.txt).
The same configuration options work from the language project directory.

This directory can be copied or renamed and configured without FlashVM, linker,
other frontends or workspace helpers. Keep the common root MIT LICENSE in a
separated distribution; generated files also carry their upstream frame notices.
Generated C and headers live only in `build/generated/` and are not source commits.
Each frontend also exposes a namespaced C library. Sequential calls reset
state; serialize calls to the same parser. See the language README for C API.

## Driver and diagnostics

[main.c](main.c) opens one source file and delegates to [api.c](api.c),
which validates UTF-8 before parsing. Malformed UTF-8, surrogates, overlong encodings, values
above U+10FFFF, incomplete sequences and embedded NUL are rejected. An initial
UTF-8 BOM is supported by the selected generator. Inputs must be seekable files.
The scanner counts **bytes**, not Unicode columns; identifier category restrictions
and escape-value semantics remain future validation work. Strings preserve bytes.

Public interface: [frontend.h](frontend.h), [api.c](api.c).

`limbo_check(bytes, size, diagnostic)` / `limbo_read(FILE*, diagnostic)`
return 1 accepted / 0 rejected; diagnostic may be NULL. Input storage and
streams belong to the caller. Serialize calls to one parser; calls after
failure are supported. Input is limited to 2 MiB UTF-8. Codes -3/-4 indicate
nesting/work exhaustion; they are implementation limits, not language errors.
Coordinates may be zero on resource failure. Syntax recognition does not
replace type, symbol or return/break context analysis.

## Syntax coverage and boundaries

Recognizes implementation/interface units, includes, module and ADT declarations,
pick variants, function definitions, grouped parameters, primitive/composite types,
constants, imports, tuples, arrays/slices, channel creation/send/receive, spawn,
case/alt/pick, loops, calls and expression precedence. AheadArrow stops an arm body
before the next outer qualifier without consuming input; strings, comments and
parenthesis/subscript nesting are skipped. Empty branch bodies are intentional.

This is an initial profile of the classic language, not a complete Inferno compiler.
Polymorphism/exception syntax is supported in 0.4.2; type/context checks are not implemented. Qualifier lookahead is not a general semantic disambiguator;
initializer braces after of are balanced by the outer-arrow resolver. Include files
are recognized as directives and are not opened or expanded. Numeric range/base
validation and Unicode identifier categories require later semantic validation.

## Checks

[tests/check.py](tests/check.py): Linux generation/build, valid/invalid syntax,
UTF-8/BOM, malformed encoding, NUL and missing input; each process is time-bounded.
A copied, renamed standalone frontend also configures, builds and passes its tests
with `-pedantic-errors`.

## Grammar rule index

[letter](limbo.atg#L257) | [trail](limbo.atg#L264) | [lead2](limbo.atg#L270) | [lead3](limbo.atg#L276) | [lead4](limbo.atg#L282) | [ascii](limbo.atg#L288) | [hex](limbo.atg#L294) | [digit](limbo.atg#L300) | [alpha](limbo.atg#L306) | [dq](limbo.atg#L312) | [sq](limbo.atg#L318) | [linechar](limbo.atg#L324) | [escaped](limbo.atg#L330) | [ident](limbo.atg#L343) | [number](limbo.atg#L353) | [radix](limbo.atg#L367) | [text](limbo.atg#L376) | [character](limbo.atg#L383) | [linecomment](limbo.atg#L412) | [Limbo](declarations.atg#L7) | [Top](declarations.atg#L14) | [NamedTop](declarations.atg#L42) | [DeclarationTail](declarations.atg#L54) | [DeclType](declarations.atg#L77) | [AdtMember](declarations.atg#L96) | [Tags](declarations.atg#L136) | [Names](declarations.atg#L149) | [Name](declarations.atg#L152) | [Type](declarations.atg#L103) | [Parameters](statements.atg#L7) | [Formal](statements.atg#L14) | [FunctionTail](statements.atg#L50) | [Block](statements.atg#L64) | [Statement](statements.atg#L69) | [LabeledStatement](statements.atg#L86) | [IfStatement](statements.atg#L151) | [WhileStatement](statements.atg#L140) | [ForStatement](statements.atg#L183) | [CaseStatement](statements.atg#L206) | [AltStatement](statements.atg#L220) | [CaseArm](statements.atg#L95) | [PickStatement](statements.atg#L250) | [PickArm](statements.atg#L255) | [ArmBody](statements.atg#L241) | [Qualifiers](statements.atg#L297) | [Qualifier](statements.atg#L300) | [Expression](expressions.atg#L7) | [Assignment](expressions.atg#L10) | [Cons](expressions.atg#L58) | [LogicalOr](expressions.atg#L73) | [LogicalAnd](expressions.atg#L76) | [BitOr](expressions.atg#L62) | [BitXor](expressions.atg#L102) | [BitAnd](expressions.atg#L115) | [Equality](expressions.atg#L128) | [Relational](expressions.atg#L141) | [Shift](expressions.atg#L158) | [Additive](expressions.atg#L177) | [Product](expressions.atg#L194) | [Unary](expressions.atg#L211) | [ArrayCreation](expressions.atg#L275) | [InitializerList](expressions.atg#L309) | [Initializer](expressions.atg#L312) | [Postfix](expressions.atg#L340) | [Subscript](expressions.atg#L364) | [Primary](expressions.atg#L343)

## Language reference

[Limbo language reference, syntax summary](https://www.inferno-os.org/inferno/papers/limbo.html).

Added labels for while/do/for/case/alt/pick, list of, unary *, checked
array forms and slices with optional bounds. See [coverage](../README.md).

## Syntax 0.4.2

Adds multiple implement modules, polymorphic function/ADT/type parameters and
for constraints, exception declarations/raises/raise/block handlers, fixed types
and conversions, **/**=, array of byte conversion, trailing list comma and omitted
slice bounds. Variadic * must be last (E1302); empty case/alt/pick and empty for
constraints are rejected. Comparison with current Inferno corrected the former
lower-bound restriction: a[:n] and a[:] are legal.
Includes are not expanded. Named and instantiated type casts are recognized. Symbol/type resolution and
complete type/value disambiguation in polymorphic arguments still need work. This is not a complete
Inferno compiler or Dis generator.

[Polymorphic example](../examples/Polymorphic.b), [upstream grammar](https://github.com/inferno-os/inferno-os/blob/master/limbo/limbo.y).

New rules / [PolyParameters](types.atg#L7) | [ForPoly](types.atg#L76) | [Raises](types.atg#L110) | [FixedType](types.atg#L150) | [Export](types.atg#L211)

[Parser coverage 0.6.0](../../PARSER_COVERAGE.md) documents XML/cast fixes and remaining boundaries.

C helpers in the authoritative ATG: [NamedCastAhead](limbo.atg#L158).

[Lexical profile 0.6.0](../../LEXICAL_PROFILE.md).

0.6.0: [AheadArrow](limbo.atg#L33).

## Interface declaration pass

[interface.h](interface.h) / [interface.c](interface.c) add a separate C99
`limbo_interfaces` library and `limbo_interface` inspector over the same Coco/R
tree. [Contract, supported declarations and native-backend reference](INTERFACES.md).
[Validation and limits](INTERFACE_VALIDATION.md).

[Own compiler priority / Приоритет Limbo](../../../compiler/limbo/OWN_COMPILER.md) ·
[Two-way .m external AS/Dis modules / Внешние модули](../../../compiler/limbo/examples/external-modules/README.md) ·
[Owned tools / Инструменты](../../../tools/UPSTREAMS.md).

[Function signatures / Сигнатуры функций](SIGNATURES.md)

Hybrid extension syntax: `table of T`, creation `table of T`, and `keysof`. Syntax acceptance does not yet provide semantic/FIR lowering. The hosted executable module and current boundary are documented in [hybrid tables](../../../disVM/examples/hybrid-table/README.md).

[Native C interface backend](NATIVE_C.md) / [Русский](NATIVE_C.ru.md).

[Outer alias resolution / Внешние алиасы](ALIASES.md) · [RU](ALIASES.ru.md).

[Generated remote scalar owner](../../../disVM/examples/remote-scalar/README.md) — `limbo_remote_owner`, C99, fn(int):int.
