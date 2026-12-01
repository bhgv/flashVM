# limbo_dis

[Русский](limbo_dis.ru.md) · [Compiler overview](../OWN_COMPILER.md)

Compile a Limbo implementation to a native-cell Dis module for DisVM.
The compiler reads the same Coco/R tree as `limbo_tree`. It resolves
the module declarations and types used by the implementation, then
emits NC64 instructions, frame and array GC maps, and signed imports
and exports. The driver runs on a POSIX host. Generated modules load
and run in native-cell DisVM, with interpreter or JIT dispatch.

## Command

```text
limbo_dis [-g] [-I directory]... -o output.dis source.b
```

| Argument | Meaning |
| --- | --- |
| `source.b` | One source file with one `implement Module;` and a matching module declaration in its source or includes. |
| `-I directory`, `-Idirectory` | Append a search directory. Relative includes first resolve beside the file that contains the directive, then in the supplied directories in order. Absolute includes use their written paths. |
| `-o output.dis` | Required output path. The file receives an NC64 module with 8-byte cells. An exported parameterless `init: fn()` is its launch entry. |
| `-g` | Also emit `output.sbl` beside the module. The map contains the generated instruction PCs, source spans, function names and named frame slots. |

Status 0 means the requested files were published. Status 1 reports a syntax,
type, coverage, resource or I/O error. Status 2 reports incorrect options.
Compilation and serialization complete before publication. Each output
replaces its destination by a same-directory rename.

## Language coverage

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

The [standalone build](../README.md) provides the tool. A native DisVM
build produces it from the bundled Coco/R C sources when no explicit
Coco/R C toolchain is configured. The native build targets
`disvm_desktop_app` and `disvm_desktop_paired` compile `desktop.b` and
`desktop-paired.b` with `limbo_dis -g` and install the matching .dis/.sbl
pairs. The launcher can also be compiled from the repository root.

```sh
limbo_dis -g -I disVM/upstream/module -I ide/dis/app \
  -o desktop-paired.dis ide/dis/app/desktop-paired.b
```

The paired desktop installation provides the mounted session and SWF that
this module uses. `run-desktop-ide.sh` starts the installed player and DisVM.
See [the native runtime guide](../../../disVM/runtime/README.md).
