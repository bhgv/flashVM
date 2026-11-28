# Hosted 64-bit Dis call types and compressed declarations

[Русский](STYX-TYPE-TABLE.ru.md) · [Writer](host/styx_export.c) · [Loader](../../disVM/runtime/vfs/module_shapes.c)

Build the CMake-hosted Limbo compiler with `LIMBO_BOOTSTRAP_CELL_BYTES=8` and zlib. The ordinary invocation retains call shapes, ADT field names and public declarations. For example, from the repository root:

```sh
build/disvm/bootstrap/limbo-bootstrap \
  -I disVM/examples/remote-scalar \
  -o build/blend-owner.dis disVM/examples/remote-scalar/blend-owner.b
```

The hosted 64-bit image uses one layout, with no metadata-mode switches. The four-byte compiler is a separate Dis target.

## Export and import types

The compiler writes the eight-byte marker `STYX64!\n` after the source path's terminating zero. It preserves the compiled names and 32-bit signatures, and uses the resolved types to emit each export and import shape. The scalar tokens are `i`, `b`, `y`, and `f`. The structural grammar includes tuple `(…)`, copied untagged value ADTs in field order, string `s`, array `a[T]`, list `l[T]`, channel `c[T]`, ref ADT `r[…]`, and Bigtable handle `h`. An individual shape has at most 48 bytes and six levels. Each table has a 65536-byte bound. If a shape cannot be encoded, the compiled linkage is still available.

Each export record contains a zero-based 32-bit export index, a 32-bit signature, two one-byte shape lengths and the counted ASCII shapes. Four bytes `0xffffffff` end the export section. Import records add a 32-bit linkage group before the same export-style fields. Their index selects a slot in that group, and a group of `0xffffffff` ends the section. Both terminators are present, including for empty tables. DisVM checks indices, signatures and shape grammar against the exact image and bounds the memory of each section. [Mounted binding contract](../../disVM/examples/remote-scalar/STYX.md#call-with-three-arguments)

## Compressed metadata

One zlib stream stores the applicable [named field maps](../../lib/styxrpc/REF_NAMES.md) and [public declaration](../../lib/styxrpc/DIS_INTERFACE.md). The maps record up to eight fields of a plain ADT at a ref or value position, including a channel element. Each name may occupy up to 63 UTF-8 bytes. The declaration preserves the full public module block, indexed names and the signatures of its functions. Use `include "catalogue.dis"` for a local image or `include "catalogue.module-info"` after a remote fetch. Other module dependencies still need their own declarations.

The loader expands the two sections under fixed bounds and validates them before publishing either. The `.ref-names` and `.module-info` files on a held Styx generation expose the decoded data. [Binary layout](../../lib/styxrpc/DIS_INTERFACE.md#image-and-styx-formats) · [Limbo binding](../../disVM/COMPILED-INTERFACES.md) · [Fetch tool](../../lib/styxrpc/reference/fetch_interface.md)
