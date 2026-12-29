# fir_source_abc_class

[Русский](fir_source_abc_class.ru.md) · [Declaration](../include/fir_abc_class.h) · [Implementation](../compiler/source_abc_module.inc)

Call `fir_source_abc_class(input, entry, unit, declarations, error, capacity,
diagnostic)` with `fir1_source_api` and `fir1_io`. The function reads the
borrowed UTF-8 `input` stream and writes marked FIR to the borrowed `entry`
stream. `unit` receives the copied imports and export. A class without
`extends` has the native `Object` base. An authored superclass
sets `FIR_ABC_AUTHORED_BASE` and supplies its qualified name and coordinates.
An interface uses `FIR_ABC_INTERFACE`. Its methods have
`abstract_member` set and no body. `unit.interfaces` retains the qualified
names and coordinates of direct interface dependencies.
`declarations` is
writable storage for the explicit constructor, slots and method streams.
Pass fresh storage or first [dispose the previous class](fir_abc_class_dispose.md).
With NULL declarations, the single-body profile applies.

For a class with an explicit constructor, use the owned constructor stream
in `declarations`. Otherwise the entry stream supplies the implicit
constructor. `constructor_parameters` counts all formals and `constructor_defaults`
holds the trailing typed values in source order. Optional parameters in
constructors and methods accept built-in `int.MIN_VALUE`, `int.MAX_VALUE`,
`uint.MIN_VALUE`, `uint.MAX_VALUE`, `Number.MIN_VALUE`, `Number.MAX_VALUE`,
`Number.NaN`, `Number.NEGATIVE_INFINITY`, `Number.POSITIVE_INFINITY` and
the eight numeric constants of `Math`.
Integer defaults must fit the declared type. The compiler folds each of
these constants into the ABC option value. Numeric defaults also accept
parentheses and the operators `+`, `-`, `*`, `/` and `%` with ordinary
precedence. The declared type is checked after folding. The grammar
recognizes signed numeric literals and the listed native constants.
For example, `angle:Number = Math.PI / 2` stores the folded Number in ABC.
[Parameter grammar](../compiler/source-grammar/as3-project.atg)

`typeof expression` evaluates its operand once at unary precedence and
returns the runtime type name as a String. The ABC instruction classifies
wildcard values at runtime, including null, undefined, functions and XML.
[Scalar grammar](../compiler/source-grammar/scalar.atg) ·
[Playback fixture](../../../flashVM/tests/fixtures/avm2/project/DefaultsDocument.as3)

`value is target` and `value as target` accept an evaluated Class value on
the right, such as a local, a call or a grouped expression. Both operands
evaluate once from left to right. A declared type name retains static
linkage. Group a class-valued member expression to select runtime lookup
when its spelling could also name a qualified type. `is` returns Boolean.
`as` retains a compatible value or returns null.
[Expression grammar](../compiler/source-grammar/as3-expressions.atg)

The FIR retains the arguments to a leading `super(...)`. Each method stream contains a complete FIR module with its
own local bindings and authored line markers. Public method declarations
retain their `override` marker. The `accessor` field identifies a Number getter or
a one-Number void setter in a class or interface. The caller retains the
entry stream and owns the successful declaration table.
`wildcard_parameters` marks the ordinary method parameters declared with
`*`. The source adapter exposes those parameters as read-only bindings.
[Parameter declaration](../compiler/source_project.c) ·
[Member metadata](../include/fir_abc_class.h)

The call returns 1 on success. On failure it closes staged member streams
and preserves the parsed export name for locating bad dependencies. The
optional `error` buffer holds `capacity` bytes. An optional `diagnostic`
receives the first source coordinates. A final I/O error can leave a
prefix in the caller stream. Serialize calls with the other source parser
entries. Link a successful result with [fir_abc_document](fir_abc_document.md).

Use [fir_source_abc_class_debug](fir_source_abc_class_debug.md) to retain stable
registers for named local bindings at source breakpoints.

## AS3 nullish coalescing and conditional member reads

The project compiler emits lazy branches for `??` and public `?.` reads and calls, preserving false, zero and empty strings.

[Coalescing and optional public members](../compiler/source-grammar/scalar.atg) · [FIR control flow](../compiler/lower_conditions.inc). Strict equality preserves non-null false values. Optional assignments and computed optional keys remain outside this subset.
