# AS1

Version 0.4.1. [Русский](README.ru.md).

Independent C99 project with a [syntax frontend](frontend/README.md) and an
[executable AVM1 profile](view/README.md). The profile shares its FIR emitter
with AS2 View and includes `asinc` calls, blocks and function definitions.
General AS1 semantic lowering and direct SWF emission remain outside the
project's current coverage.

Configure this directory with the same explicit tool paths as in the frontend guide:

```sh
cmake -S . -B build \
  -DCOCOR_ROOT=/path/to/coco-r-C \
  -DCOCOR_EXECUTABLE=/path/to/coco-r-C/cocor
cmake --build build
ctest --test-dir build --output-on-failure
```

`as1_parse` accepts `--help` and `--version` without a source file.
The [`as1_viewc` reference](view/README.md) explains how to build a SWF and
how to select the shared backend for a detached AS1 checkout.

## C API

`frontend/frontend.h`: `as1_check(bytes, size, diagnostic)` and
`as1_read(FILE*, diagnostic)` return 1 accepted / 0 rejected. The caller owns
the input buffer/stream; the library prints nothing, closes no input and never
exits. Diagnostic fields: code, line/column, byte offset, message. NULL diagnostics
are allowed. Maximum input: 2 MiB. CMake target: `as1_frontend`. Generated global
symbols have a language prefix; multiple libraries can link into one IDE. State
resets before every call, but each parser requires external serialization (not
reentrant). `tests/embed.c` checks in-process recovery after invalid input.

### in operator

Relational `in` and for-in/classic-for disambiguation are supported. The initial
for clause uses NoIn; groups, arguments, subscripts and literals locally restore
ordinary expressions. Function bodies own their expression context. Productions:
Relational, ForStatement, GroupedExpression, Arguments, Subscript. This is syntax
recognition, not property enumeration or FIR lowering.

[Grammar](frontend/as1.atg): Relational/ForStatement. [Example](examples/in.as).

### C API parsing limits

Recursive grammar boundaries are limited to 512 active calls and 4000000 visits.
Exhaustion reports diagnostic.code -3/-4 instead of terminating the IDE; the next
file can still be parsed. Counters and Coco/R state reset before each call.
Resource-failure coordinates may be zero. Limits do not count parentheses:
one expression level traverses several productions. This is an implementation
bound, not a language-syntax change. Parsing stays authoritative in .atg; guards
are C99.

[Detailed examples](examples/README.md).

[Lexical profile 0.6.0](../LEXICAL_PROFILE.md).
