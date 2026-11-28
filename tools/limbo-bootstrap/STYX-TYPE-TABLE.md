# Compile Styx types and public declarations into Dis images

[Русский](STYX-TYPE-TABLE.ru.md) · [Compiler hook](host/styx_export.c) · [Loader](../../disVM/runtime/vfs/module_shapes.c)

Use the CMake-built hosted Limbo bootstrap with
`LIMBO_BOOTSTRAP_CELL_BYTES=8`. Its default images retain resolved typed
call shapes, supported ref ADT field names and the public module
declaration. For example, from the repository root with a native build:

```sh
build/disvm/bootstrap/limbo-bootstrap \
  -I disVM/examples/remote-scalar \
  -o build/blend-owner.dis disVM/examples/remote-scalar/blend-owner.b
```

| Build | Export/import table | Additional sections |
| --- | --- | --- |
| Default hosted 64-bit | `STYXCS3!`, managed types | Supported ref names and the public declaration |
| `-D L` | `STYXCS1!` or `STYXCS2!`, legacy scalar types | None |
| `-D LG` | `STYXCS1!` or `STYXCS2!`, managed types | None |
| Four-byte CMake target and shell bootstrap | Classic code generation | No new sections |

The updated hosted loader reads old and new images. Use the legacy options
when the target loader predates the new format. The previous explicit
`-D RGN` spelling also produces the new default metadata.

## Export and import shapes

The compiler preserves legacy export names and 32-bit Dis signatures. The
table follows the terminating zero of the legacy source path. The compiler
writes shape tokens from the resolved types of the source and its included
interfaces. Shapes describe scalars `i`, `b`, `y`, `f`, and tuples. The
managed profile adds string `s`, array `a[T]`, list `l[T]`, channel
`c[T]`, ref ADT `r[…]` and the recognized graph handle `h`. A shape has
up to 48 bytes and up to six levels. Unsupported and oversized shapes
are omitted. Each section has a budget of 65536 bytes.

Each export record has a zero-based 32-bit export index, a 32-bit signature,
two one-byte shape lengths and the counted ASCII shapes. Four bytes
`0xffffffff` terminate the export section. `STYXCS2!` adds a separate
import section. Each import record adds its zero-based 32-bit linkage group
before the export-style record. The index identifies a slot in the group.
Entries are in group and slot order, with a group number of `0xffffffff`
at the end. `STYXCS3!` includes both terminators even if sections are empty.

DisVM checks indices and signatures against the decoded Dis linkage. A
mounted typed loader compares the precise name and signature and, when both
are available, the expected and offered shape. The current gateway
implements a subset of Limbo's type system. [Published profiles](../../disVM/native/terminal/UNIBUS-SERVER-LOAD-PROFILE.md#compiled-types) ·
[Mounted typed calls](../../disVM/examples/remote-scalar/STYX.md#call-with-three-arguments)

## Named ADT fields

The optional [field-name table](../../lib/styxrpc/REF_NAMES.md#wire-format)
follows the import terminator in the `STYXCS3!` image. It indexes each
supported ref position in the same order used for its positional shape.
A site supports up to eight fields of at most 63 UTF-8 bytes per name.
When a map cannot fit, the callable export can retain the positional
schema. DisVM checks name entries against the export order, signatures and
shapes, and publishes the applicable entries in the held generation's
`.ref-names`. [AS2 example](../../lib/styxrpc/examples/disvm/LIVE_STAGE.md#named-adt-calls)

## Public module declaration

A separate section stores the checked public module block with an index of
its declared names and supported scalar constants. The compiler uses that
section for `include "catalogue.dis"`. If the public module declaration
depends on another interface, include that dependency in the caller.
The image omits the section when the compiler cannot identify one source
block or encode it within format limits. The compiled signatures and
runnable code remain available in this case. [Binding guide](../../disVM/COMPILED-INTERFACES.md) ·
[Shared format](../../lib/styxrpc/DIS_INTERFACE.md)
