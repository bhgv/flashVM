# Machine-level FIR for NC64 Dis

[Русский](NC64_LINK.ru.md) · [Limbo compiler](../../../compiler/limbo/OWN_COMPILER.md) ·
[Linker reference](../../../linker/nc64/swl_link_nc64.md)

The native Limbo compiler resolves types and selects Dis instructions before it
builds FIR. The compiler and linker share the in-memory records in
[fir_nc64.h](../include/fir_nc64.h). The records retain instruction opcodes and
addressing modes, plus module data, frame and GC descriptors, and import and
export metadata. A code reference holds a symbolic instruction ID.

The linker assigns successive PCs in output order and resolves direct branches,
calls, entry points, jump-table cells, and exception ranges. PCs are instruction
indices. Frame and module-data offsets count bytes. The linker selects the
signed 30-bit variable-width encoding and writes fixed 32-bit relocation fields
in big-endian order. It builds one complete `.dis` image before calling its
output writer. The module loader resolves external imports through their
existing names and signatures.

The compiler's symbol map uses the same instruction order as the linker.
The records are kept in memory for the duration of one module compilation.
The textual [FIR 1.0 scalar pipeline](DIS_BACKEND.md) has its own source and
optimization profile.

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

[Lowering of retained instructions](../../../tools/limbo-bootstrap/host/fir_dis.c) ·
[FIR storage](../nc64/module.c) ·
[NC64 linker tests](../../../linker/nc64/test_link.c)
