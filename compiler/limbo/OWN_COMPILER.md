# Limbo compiler and native Dis modules

[Русский](OWN_COMPILER.ru.md) · [Coco/R API](frontend/README.md) ·
[limbo_dis command](dis/limbo_dis.md) · [Dis/SWF external modules](examples/external-modules/README.md)

[Run .bs scripts in sh](SCRIPT.md)

The native DisVM build uses `limbo_dis` for Limbo programs, standard libraries,
embedded services and the paired IDE. Coco/R parses the main source and each
include. It supplies exact token spans to the retained semantic passes, which
resolve declarations, type-check the program and select NC64 instructions.
The compiler lowers those instructions into
[machine-level FIR](../../fir/v1/doc/NC64_LINK.md). The linker encodes the
final `.dis` image and resolves its code addresses.

## Toolchain boundaries

- The retained semantic and ABI code comes from the pinned C Limbo compiler.
  The build adapts a small number of integration points in generated copies.
  The original C and Limbo files remain in the
  [upstream selection](../../tools/limbo-bootstrap/UPSTREAM.json).
- `limbo_dis -g` also produces the `.sbl` map for the final instruction order.
  `limbo_dis -a -t Module` generates matching C layouts and builtin dispatch
  tables from checked interface declarations.
- `limbo_tree` and `limbo_interface` expose the Coco/R syntax tree and interface
  catalog. `limbo_bindings` uses that catalog to make C99 and Python scaffolds,
  AS module adapters and callers, or neutral JSON descriptors. One `.m` can
  describe a Dis or external module.
- `fir1_source` implements the
  [numeric source profile](../../fir/v1/doc/SOURCE_SYNTAX.md). Its `-g` output
  records high-level FIR origins and scopes. The native module compiler uses
  the machine-level FIR representation and the Dis `.sbl` map.
- The standalone `limbo-bootstrap` executable serves the native compiler
  oracle tests and the separate classic toolchain.

Dis and SWF keep their own execution, scheduling and heaps. The
[external module contract](examples/external-modules/README.md) uses typed
values and capabilities to cross that boundary.

[Structured function signatures](frontend/SIGNATURES.md) ·
[Dis source maps](symbols/README.md)
