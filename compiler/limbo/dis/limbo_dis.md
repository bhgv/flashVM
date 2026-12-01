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

- Typed module loads, local and imported fixed-arity calls, and module-qualified
  constants. Literal string and integer constants and grouped `iota` arithmetic
  with addition or subtraction are supported.
- `byte`, `int`, `big`, `real`, `string`, arrays, tuples, nonrecursive ADT fields,
  and references to those ADTs. Ordinary ADT constructors create values or
  allocate references with a GC map. Supported operations include array creation,
  element reads, slices, numeric conversions, string operations and tuple
  assignment to locals.
- Inferred locals, arithmetic and comparisons, short-circuit conditions,
  `if/else`, `for`, `while`, `do/while`, unlabeled loop transfers, `return` and
  string `raise`. Sys formatting accepts literal formats with checked
  integer, big, real or string arguments and the argument-free `%r` and `%%`.
- Typed local declarations and private globals without explicit initializers.
  Scalars start at zero and pointer cells start at nil. Included source fragments
  may define functions and ordinary private ADTs. The source map identifies their
  original files and also describes private global slots.
- Buffered and rendezvous `chan of` values use scalar or mapped payloads.
  `<-` and `<-=` use Dis's blocking operations. Direct `spawn` accepts
  a local or imported nonvariadic function without a result.
- Tagged ADTs with common fields and `pick` variants. The compiler supports
  variant constructors, `tagof`, narrowed bindings in `pick` and scoped ADT
  imports from a typed module instance.
- Recursive ADTs, `case`, `alt`, exception handlers,
  exported globals, polymorphism and table operations still need lowering here. The FIR expression pipeline owns
  its existing table operations. The C native module generator uses its
  separate interface entry point.

The driver bounds each source at 2 MiB, each call at 16 arguments and each
native frame at 8 KiB. Diagnostics identify the source location of an
unsupported construct. An invocation compiles a single module synchronously.
Parallel builds use one process per module.

## Build and run

The [standalone build](../README.md) provides the tool. A native DisVM
build produces it from the bundled Coco/R C sources when no explicit
Coco/R C toolchain is configured. From the repository root, an example
that builds the deployed launcher is

```sh
limbo_dis -g -I disVM/upstream/module -I ide/dis/app \
  -o desktop-paired.dis ide/dis/app/desktop-paired.b
```

The paired desktop installation provides the mounted session and SWF that
this module uses. `run-desktop-ide.sh` starts the installed player and DisVM.
See [the native runtime guide](../../../disVM/runtime/README.md).
