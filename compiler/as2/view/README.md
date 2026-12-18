# AS2 display profile → FIR → SWO → SWF

[Русский](README.ru.md) · [Shared AS2 frontend](../frontend/README.md) ·
[Library API](view.h) · [Coco/R profile grammar](view.atg) ·
[Executed IDE source](../../../ide/as2/editor-view.as) ·
[FIR operations](../../../fir/v1/doc/AS_PROPERTIES.md)

The AS2 project provides a bounded executable profile through the common
pipeline. [AS1 View](../../as1/view/README.md) shares its emitter for AVM1.

**AS2 frontend → FIR 1.0 → verification/peepholes → target compiler → SWO → SWL → SWF.**

`as2_check` validates the full input before the generated Coco/R profile parser
lowers supported constructs to textual FIR. This frontend contains no AVM1 opcode
emitter. Existing FIR operations handle constants, coercion and arithmetic.
Dynamic AS operations handle globals, member reads and stores, and method calls. The FIR AVM1 backend emits
target instructions, and the existing SWL linker creates the SWF container.

The IDE embeds the linked SWF and executes its actions in FlashVM for every
complete view. No compiler, parser, Node or Python is needed by the running IDE.
Dynamic Unicode strings and owner-local UI objects are bound in its FlashVM
context; Dis passes checked values, never native heap addresses.

## Implemented source profile

Nonempty sequences of explicit-semicolon assignments are supported:
`object.property = expression;`, `object[key] = expression;` and
`global = expression;`. Named receiver methods can also be used as statements,
as in `_root.gotoAndStop(3);`. Member reads accept both `object.property` and
`object[key]`. Expressions support
global reads, decimal numbers, booleans, double-quoted UTF-8
strings, and named method calls with zero to eight arguments. The receiver is
evaluated first, then arguments from left to right. The operators `+ - * /` use ordinary precedence.
Unary `!` inverts AVM1 truthiness.
`&&` and `||` keep the selected operand's value and skip the right operand
when the left operand determines the result. Comparisons support
`== != === !== < <= > >=`. Bitwise `& | ^ << >> >>>` use the AVM1
32-bit integer rules. Parentheses group expressions.
`+` lowers to dynamic `as.add`; the other arithmetic operators explicitly
convert operands with `as.to_number` before f64 arithmetic. Values retain AS
semantics, including strings passed to a property. The LHS owner and computed key are evaluated before the RHS.
`+= -= *= /= %= &= |= ^= <<= >>= >>>=` update the same slot and return its
new value. Prefix `++` and `--` return the updated number. Postfix returns
the old number. For example, `items[index++] += 2;` advances the index once
and updates the element at the original index. `trace(expression);` emits
the AVM1 trace action, which an embedding host can display.
For fractional frame motion, use `this._rotation += 0.2;`. A decimal point
or exponent makes the literal an f64 value. Forms include `.2`, `2.` and `2e-1`.
Whole literals without a point or exponent must fit the nonnegative int32 range.
Use `new Error("Missing field")`, `new flash.geom.Point(2, 3)` or
`new constructors[index](value)` to create an instance through FlashVM.
The compiler reads the constructor once, then evaluates up to eight arguments
from left to right. Omitting parentheses passes zero arguments.
`[]` and dense literals such as `[left, right]` create an Array with up to eight
elements. Use [Limbo types](LIMBO-VALUES.md) for named records and typed channels.
`ref binding`, `ref object.property` and `ref object[key]` capture a slot for
the [reference API](../../../flashVM/doc/AS_VARIABLE_REFS.md).
Identifiers and separators are ASCII. UTF-8 `//` comments
may end at EOF. The profile uses CR/LF line boundaries.

Braced `if (expression) { ... }` supports an optional braced `else`. A braced
`while (expression) { ... }` reevaluates its condition before each iteration,
using AVM1 truthiness. The entire unit can be a single
`function name() { ... }` with up to eight distinct named parameters.
Its last statement may return an expression. The SWF initializer installs that method on
the root MovieClip. FlashVM calls `onEnterFrame` on timeline ticks, and a script
can call another named method on `_root`. SSA temporaries are
local to each invocation. Plain assignments follow normal AVM1 name resolution.
When statements follow the first function definition, the unit runs as an
initializer. Definitions bind in the active scope and can be called inline.

`asinc foo(...);` runs an ordinary named function on a new OS thread and
discards its result. `asinc { ... }` runs a block as soon as it is reached.
Invoking a function defined with `asinc function` starts a thread and returns a
task handle. The compiler tracks lexical captures. See
[the task contract](../../../flashVM/doc/ASINC_TASK.md) for publication and
the limits on detached values.

In `object.items[index].name = expression;`, the owner and keys are
evaluated left to right before the right-hand side. See the
[shared cell example](../../../flashVM/doc/STYX_RPC_NAMED_PATHS.md).

Early returns, other loop forms, classes and type annotations remain
outside the profile. The AS2 syntax frontend
can recognize more than this profile; unsupported lowering fails explicitly.
Bounds: source 16 KiB, names 253 bytes, spelled string contents 255 bytes,
staged FIR 64 KiB. Quoted strings support `\"`, `\\`, `\n`, `\r` and `\t`. Assignment comments
retain source line/column/byte positions; they are not full debugger source maps.
The profile currently targets AVM1/SWF. Dis rejects these AS object operations
until a typed foreign-object adapter/backend exists; it does not reinterpret them.

## Build and run the complete pipeline

From the repository root, after building the bundled Coco/R generator:

```sh
# Build the AS2 frontend and its CLI/library profile together.
cmake -S compiler/as2 -B build/as2 \
  -DCOCOR_ROOT="$PWD/tools/coco-r-C/upstream" \
  -DCOCOR_EXECUTABLE="$PWD/build/cocor/cocor"
cmake --build build/as2 -j4
ctest --test-dir build/as2 --output-on-failure
# FIR and SWL remain independently buildable tools.
cmake -S fir/v1 -B build/fir \
  -DCOCOR_ROOT="$PWD/tools/coco-r-C/upstream" \
  -DCOCOR_EXECUTABLE="$PWD/build/cocor/cocor"
cmake --build build/fir -j4
cmake -S linker -B build/linker
cmake --build build/linker -j4
# Every artifact is explicit and inspectable; the frontend never creates SWF.
build/as2/view/as2_viewc ide/as2/editor-view.as build/editor-view.fir
build/fir/fir1 check build/editor-view.fir
build/fir/fir1_opt build/editor-view.fir build/editor-view.opt.fir
build/fir/fir1 object build/editor-view.opt.fir build/editor-view.swo
build/linker/swl link build/editor-view.swf build/editor-view.swo
```

The root `build-workspace.sh --projects desktop-ide` builds/reuses AS2, FIR and
SWL first. Direct editor CMake takes explicit `DVM_AS_VIEW_COMPILER`,
`DVM_FIR_COMPILER`, `DVM_FIR_OPTIMIZER`, `DVM_SWF_LINKER` paths. Its native build
retains `.fir`, `.opt.fir`, `.swo`, `.swf` under `native/`; only the linked container
is embedded by the byte-copy resource tool. That tool parses no source language
and generates no target instructions.

`compiler/as2/view` also builds separately with explicit Coco/R paths, using
`../frontend`. Detach the whole AS2 language project, not this directory alone.

## Library/CLI and failure contracts

Target `as2_view`, API `as2_view_compile` and CLI `as2_viewc` share the same code.
The caller owns input/output/diagnostic and serializes calls with the shared AS2
frontend. The library performs no file I/O or subprocess calls and retains no
input pointer. Failure sets `written=0`, leaves output unchanged, and recovers
scanner allocation failure at the API boundary. Internal buffers are reused.
It is not reentrant or concurrently callable. The CLI writes FIR bytes, with no
terminating NUL in the product. Failed parsing leaves the old file unchanged;
callers must honor its nonzero exit status. The IDE build stops on any stage error.

## Evidence and remaining scope

The embedding test checks nested calls, UTF-8 strings, failure recovery and
atomic output on capacity failure. FIR tests check operation types, effect ordering, canonical roundtrip and
Dis rejection. `disvm_as_view_execution` loads the **linked SWF** into FlashVM,
changes geometry and checks Unicode values across GC. Graphical browser replay
checks actual TextField pixels, row highlighting and native mouse actions. These
are separate from physical desktop/touch acceptance. The [paired terminal](../../../ide/examples/paired-terminal/README.md)
uses this compiler to receive and reply on `styxTerminal` and verifies the final pixels.

General AS AST/FIR lowering, function bodies, full source maps and migration of
remaining C-rendered editor widgets stay open. Document/browser policy is Limbo;
AS handles the implemented TextField content/geometry; native font/raster/window
and OS ports provide primitives.

Initializer and `onEnterFrame` units use `@ide_view`. Other root methods use
`@ide_view_<name>` so their SWO objects can be linked together. Root method names
are limited to 244 ASCII bytes to fit the generated module name.

The view profile also supports [variable references](../../../flashVM/doc/AS_VARIABLE_REFS.md). `ref [1, 2, 3]` and `ref "text"` hold the literal in a private cell.

[Limbo values, ADTs and typed channels](LIMBO-VALUES.md).
