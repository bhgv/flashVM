# limbo_dis

[Русский](limbo_dis.ru.md) · [Compiler overview](../OWN_COMPILER.md) ·
[Machine-level FIR](../../../fir/v1/doc/NC64_LINK.md)

Compile a Limbo implementation to a native-cell Dis module. Coco/R supplies the
tokens for the source and includes. The semantic passes select instructions,
frame and array GC maps, and import and export signatures. The compiler passes
machine-level FIR to the linker. Linked modules run with the interpreter or JIT.

## Command

```text
limbo_dis [--subset] [-g] [-I directory]... -o output.dis source.b
limbo_dis [-I directory]... -a -t Module interface.m
```

| Argument | Meaning |
| --- | --- |
| `source.b` | Source with `implement Module;` and the corresponding module declaration in the source or its includes. |
| `-I directory`, `-Idirectory` | Append a search directory. In the native workspace profile, relative includes try the primary source directory, followed by search directories in order. Absolute includes use their written paths. |
| `-o output.dis` | Output module with 8-byte NC64 cells. A runnable module exports `init` as its entry. |
| `-g` | Write a sibling `output.sbl` with final instruction PCs, source spans, function names and named frame slots. |
| `-a -t Module interface.m` | Generate the native C declarations and dispatch table for the selected module on stdout. Use an `include` directive for other module declarations it needs. This mode requires the retained semantic SDK. |
| `--subset` | First argument to use the standalone semantic subset. A build without the retained SDK uses this subset by default. Both modes link through FIR. |

Status 0 indicates success. Native mode returns 1 on a compilation, link, I/O or
usage error. With `--subset`, status 2 identifies a usage error. Both modes stage
the Dis and symbol files beside their destinations before publishing. Each
artifact replaces its destination by rename. Parallel builds use one compiler
process per module.

## Native workspace coverage

The native build uses the retained semantic passes for regular Limbo programs
and Dis extensions used by the runtime. It covers recursive and tagged ADTs,
methods, list operations, exception handlers, channels and module linkage.
Each source file is bounded by the Coco/R input limit of 2 MiB. See the
[compiler overview](../OWN_COMPILER.md) for the toolchain and provenance.

## Standalone semantic subset


- Typed module loads and callable imports. Function arguments and results can
  carry module instances with a complete callable interface. Reference numbering
  and sorted function names are part of the structural linkage signature.
  Module and file-scope `type` aliases and list types in signatures are supported.
- `byte`, `int`, `big`, `real`, `string`, arrays, tuples, nonrecursive ADT fields
  and references to those ADTs. Arrays support consecutive initializers,
  a sized wildcard fill, element stores and open-ended slice assignment.
  String subscripts support rune stores. ADT constructors create values or
  allocate references with a GC map.
- Inferred locals, arithmetic, comparisons, short-circuit conditions,
  `if/else`, `for`, `while`, `do/while`, `return` and string `raise`.
  `case` accepts int, big and string selectors, constant labels, inclusive
  ranges, `or` and a wildcard. Grouped constants can use `iota` and
  addition or subtraction. Sys formatting checks literal format strings.
- Typed local declarations and private globals without explicit initializers.
  Scalars start at zero and pointer cells start at nil. Frame slots retain
  their GC layout when reused across expression lifetimes and lexical blocks.
  Source maps describe named slots and source positions in included fragments.
- Buffered and rendezvous `chan of` values use scalar or mapped payloads.
  `<-`, `<-=` and `alt` use the VM's channel operations. `alt` supports direct
  sends and receives, single-name inferred receive bindings and a nonblocking
  wildcard. Direct `spawn` accepts a local or imported nonvariadic function
  without a result.
- Tagged ADTs support common fields, variant constructors, `tagof`, narrowed
  bindings in `pick` and scoped ADT imports from a typed module instance.
- Recursive ADTs, exported ADT methods, exception handlers, exported globals,
  polymorphism, list operations and table operations remain outside this
  backend's coverage.
  The FIR expression pipeline owns its existing table operations. The C native
  module generator uses its separate interface entry point.

The driver bounds each source at 2 MiB, each call at 16 arguments and each
native frame at 8 KiB. Diagnostics identify the source location of an
unsupported construct. An invocation compiles a single module synchronously.
Parallel builds use one process per module.

## Build and run

Run `./build-workspace.sh --projects limbo` from the repository root to build the
compiler. The [independent build guide](../README.md) gives explicit generator
and source SDK options. Native DisVM builds use the included Coco/R generator
by default. The runtime installs the compiler as `limbo-native`. The following
command builds the paired desktop launcher from the repository root.

```sh
limbo_dis -g -I disVM/upstream/module -I ide/dis/app \
  -o desktop-paired.dis ide/dis/app/desktop-paired.b
```

The paired desktop installation provides the mounted session and SWF that
this module uses. `run-desktop-ide.sh` starts the installed player and DisVM.
See [the native runtime guide](../../../disVM/runtime/README.md).
