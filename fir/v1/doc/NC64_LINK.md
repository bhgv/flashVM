# Machine-level FIR for NC64 Dis

[Русский](NC64_LINK.ru.md) · [Limbo compiler](../../../compiler/limbo/OWN_COMPILER.md) ·
[Linker reference](../../../linker/nc64/swl_link_nc64.md)

`limbo_dis` and `fir1 dis` both lower to machine-level FIR. The
[shared records](../include/fir_nc64.h) hold selected NC64 opcodes and addressing
modes, module data, frame and GC descriptors, and import and export metadata.
Code references hold symbolic label IDs.

`fir1 dis` places labels at the entries of verified FIR blocks and within
instruction sequences such as comparisons and checked shifts. It selects the
machine instructions once. The linker resolves labels in output order and
encodes the instruction count in the module header. `fir_dis`,
`fir_run(FIR_DIS, ...)` and the built-in DisVM compiler service use this path.

The linker assigns successive PCs in output order and resolves direct branches,
calls, entry points, jump-table cells, and exception ranges. PCs are instruction
indices. Frame and module-data offsets count bytes. The linker selects the
signed 30-bit variable-width encoding and writes fixed 32-bit relocation fields
in big-endian order. It builds one complete `.dis` image before calling its
output writer. The module loader resolves external imports through their
existing names and signatures.

`limbo_dis -g` produces a symbol map in the linker's instruction order.
The [FIR 1.0 pipeline](DIS_BACKEND.md) uses FIRDBG1 for source origins. Both
paths hold their machine records in memory until the module is linked.

## Build and inspect

Build the workspace compiler with source-owned Coco/R. Run from the repository root.

```sh
./build-workspace.sh --projects limbo
out/limbo/limbo_dis -g -I disVM/upstream/module \
  -o console-check.dis disVM/examples/console-check/main.b
```

This builds a native NC64 image and its sibling `console-check.sbl`. Run the
image with the [native DisVM runner](../../../disVM/runtime/README.md) and
inspect the symbol map with [sblquery](../../../compiler/limbo/symbols/README.md).

[Scalar FIR lowering](../compiler/nc64/scalar.c) ·
[Table and string lowering](../compiler/nc64/table.c) ·
[Lowering of retained instructions](../../../tools/limbo-bootstrap/host/fir_dis.c) ·
[FIR storage](../nc64/module.c) ·
[NC64 linker tests](../../../linker/nc64/test_link.c)
