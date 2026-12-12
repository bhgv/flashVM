# AS3: source → FIR → SWF

[Русский](README.ru.md). Teaching subset: [coverage](../../doc/COVERAGE.md).

`main.as` is the source; `expected.fir` is readable expected IR;
`expected.txt` contains expected trace lines. Result: **5.75**.

All operands are numeric literals, so the adapter can select f64 operations.
Strings, classes and dynamic source-language addition are rejected.
The example below uses the numeric AVM1 profile. Use the same verified FIR
with [fir1 abc](../../doc/fir1_abc.md) to build a SWF 9 for AVM2.

From the repository root, after [building](../../README.md):

```sh
build/fir1/fir1_source as3 --input fir/v1/examples/as3/main.as build/fir1/as3.fir
build/fir1/fir1 check build/fir1/as3.fir
build/fir1/fir1 opt build/fir1/as3.fir build/fir1/as3.opt.fir
build/fir1/fir1 object build/fir1/as3.opt.fir build/fir1/as3.swo
build/linker/swl link build/fir1/as3.swf build/fir1/as3.swo
```

Example API: `trace(value)` prints the computed number; `value` is its single
argument. [FIR operations](../../doc/FORMAT.md), [CLI](../../compiler/README.md),
[optimisation](../../optimiser/README.md), [execution checks](../../doc/TESTING.md).
Local viewer: `python fir/v1/view_docs.py`.

`variables.as` demonstrates initialized declarations and reassignment with fresh SSA values. Output: 36, then 42.

## Extended numeric example and optimizer

[syntax.as](syntax.as) comments each computation; syntax.txt records the expected trace.
variables.as/variables.b demonstrates mutable bindings; variables.fir shows SSA.
expected.fir is readable FIR input, not a binary object. Edit FIR and reverify it
before compiling; no silent optimizer pass is implied.

```sh
build/native-fir/fir1_source as3 --input fir/v1/examples/as3/syntax.as build/native-fir/demo.fir
build/native-fir/fir1 check build/native-fir/demo.fir
build/native-fir/fir1_opt build/native-fir/demo.fir build/native-fir/demo.opt.fir
build/native-fir/fir1 object build/native-fir/demo.opt.fir build/native-fir/demo.swo
build/native-linker/swl link build/native-fir/demo.swf build/native-fir/demo.swo
```

C API streams/buffers belong to the caller; FIR contains no VM structure pointers.
Serialize parser calls; snapshot callbacks borrow IR until return. Optimization
preserves trace/channel effects and source profiles; f64 is not rewritten with
fast-math. The scalar AS3 frontend supports masked bit shifts, remainder and
ordered Number comparisons on the ABC path. Cross-built compilers execute on their target machine.
[Native/cross builds](../../../../BUILDING.md),
[C tutorial combining all stages](../../../../linker/examples/ide/README.md).
