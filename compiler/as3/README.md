# AS3 frontend 0.8.0

[`frontend/grammar/`](frontend/grammar/) is the authoritative Coco/R parser source; the driver is C99.
The frontend checks syntax and produces declaration or syntax trees.
The syntax tree records statements, operators, their operands and byte ranges.
The binding pass associates name uses with local declarations and catalog IDs.
Type checking and ABC generation are separate compiler stages.
It accepts package/import, class/interface, extends/implements, modifiers,
var/const, signatures, blocks, loops, exceptions and is/as expressions.
E4X/XML, metadata, Vector.<T> and regexp syntax are now recognized; see the current extension contract below.
Modifier combinations, return and const validity need a future semantic pass.
The separate AS3 → FIR → AVM1 tutorial lives in `../../fir/v1`; it is not AVM2.

```sh
cmake -S compiler/as3 -B build/as3 -DCOCOR_ROOT="$COCO_DIR" -DCOCOR_EXECUTABLE="$COCO_DIR/sources/cocor"
cmake --build build/as3
ctest --test-dir build/as3 --output-on-failure
build/as3/frontend/as3_parse example.as
```

External dependency: [bhgv/coco-r-C](https://github.com/bhgv/coco-r-C).

Examples: `examples/Counter.as` and `examples/ICounter.as` exercise class and
interface productions. Run each with `as3_parse`. Functions and parameters use
FunctionTail/Parameter; operators use the precedence chain Assignment through
Primary; type declarations use TypeDeclaration/Member/Signature. Diagnostics
include file, byte-based line/column and generated Coco/R error number. Status:
0 syntax accepted, 1 rejected, 2 command/I/O failure. UTF-8 and NUL are validated
before scanning. A detached renamed `as3` directory builds without siblings.

CLI: `--help`, `--version` (no source file required; status 0).

## C API

[Collect a declaration tree](frontend/as3_collect_declarations.md) · [Free the result](frontend/as3_declarations_free.md).

[Collect statements and expressions](frontend/as3_collect_syntax.md) · [Free the syntax tree](frontend/as3_syntax_free.md).

[Bind names](frontend/as3_bind_program.md) · [Free the program](frontend/as3_program_free.md).

`frontend/frontend.h`: `as3_check(bytes, size, diagnostic)` and
`as3_read(FILE*, diagnostic)` return 1 accepted / 0 rejected. The caller owns
the input buffer/stream; the library prints nothing, closes no input and never
exits. Diagnostic fields: code, line/column, byte offset, message. NULL diagnostics
are allowed. Maximum input: 2 MiB. CMake target: `as3_frontend`. Generated global
symbols have a language prefix; multiple libraries can link into one IDE. State
resets before every call, but each parser requires external serialization (not
reentrant). `tests/embed.c` checks in-process recovery after invalid input.

### in operator

Relational `in` and for-in/classic-for disambiguation are supported. The initial
for clause uses NoIn; groups, arguments, subscripts and literals locally restore
ordinary expressions. Function bodies own their expression context. Productions:
Relational, ForStatement, GroupedExpression, Arguments, Subscript. This is syntax
recognition, not property enumeration or FIR lowering.

[Grammar](frontend/grammar/): Relational/ForStatement. [Example](examples/in.as).

### Declarations and functions 0.3.5

Default parameters, a final `...rest`, for-each, multiple catch handlers,
namespace/use-namespace declarations and `ns::name` qualifiers are supported.
Package functions/variables accept modifiers; get/set methods are recognized.
`void` is a return type only. A required parameter after an optional one fails
with E1201; any parameter after rest fails with E1203; E1202 rejects classic
three-clause for-each. each/get/set remain contextual names, not globally reserved
words. Parameter lists iterate without stack growth proportional to their size.

[Grammar](frontend/grammar/): Declaration, Parameters, ParameterItem, MethodName,
NamespaceDeclaration, UseNamespace, CatchClause. [Example](examples/Functions.as).
The binding API exposes lexical definitions, catalog import matches and
namespace uses for type and modifier checks and ABC generation.

### C API parsing limits

Recursive grammar boundaries are limited to 512 active calls and 4000000 visits.
Exhaustion reports diagnostic.code -3/-4 instead of terminating the IDE; the next
file can still be parsed. Counters and Coco/R state reset before each call.
Resource-failure coordinates may be zero. Limits do not count parentheses:
one expression level traverses several productions. This is an implementation
bound, not a language-syntax change. Parsing stays authoritative in .atg; guards
are C99.

[Detailed examples](examples/README.md).

## Current syntax 0.5.0

Supports ASI/restricted line breaks; declaration/member metadata; nested
Vector.<...>; regexp with g/i/m/s/x and duplicate-flag checks; E4X XML/XMLList,
comments, CDATA, PI, expression-interpolated names/values, attribute/wildcard/
namespace/computed selectors, descendants and filters; default xml namespace.
XML interpolations use the ordinary Coco/R expression grammar, including nested
XML/regexp. Shift operators remain ordinary operators outside type context.
Static closing names, delimiters, Unicode XML names, reference spelling,
numeric reference ranges, comments and PI are checked. Entity/namespace/type
resolution, DTD and complete regexp-engine compatibility are not implemented. This is not complete XML validation or E4X execution.
The syntax tree preserves XML interpolation expressions for subsequent
binding and assignment-target checks.

[XmlVector.as](examples/XmlVector.as) is a syntax example; see the examples README.

[Lexical profile 0.6.0](../LEXICAL_PROFILE.md).
