# Compile Styx type metadata into a Dis image

[Русский](STYX-TYPE-TABLE.ru.md) · [Compiler hook](host/styx_export.c) · [Loader](../../disVM/runtime/vfs/module_shapes.c)

Use the CMake-built hosted Limbo bootstrap with
`LIMBO_BOOTSTRAP_CELL_BYTES=8`. Ordinary Dis compilation retains the
resolved argument and result types for exports and imports by default. For example, from the
repository root with an existing hosted build:

```sh
build/scalar-runtime/bootstrap/limbo-bootstrap \
  -I disVM/examples/remote-scalar \
  -o build/blend-owner.dis disVM/examples/remote-scalar/blend-owner.b
```

The compiler retains the existing export name and 32-bit Dis signature.
It writes the type table after the legacy source-path terminator, using
the types already resolved from the implementation and its included
interfaces. The CMake four-byte target and the shell bootstrap emit
legacy images. Hosted DisVM also loads previously compiled images
without the table.

The table describes `int`, `big`, `real` (token `f`), `byte` (token `y`), nested tuples and references to
untagged, non-polymorphic ADTs with scalar `int` and `big` data fields.
Each shape has at most 48 bytes and each value has at most six levels of
types. Unsupported exports or shapes beyond those bounds are omitted.
The table body is at most 65536 bytes. If the next record would exceed
that bound, the compiler ends the table at the previous record. The export-only marker is `STYXCS1!`. It is followed by
records in export order and a four-byte `0xffffffff` terminator. Each
record contains a big-endian 32-bit export index and signature, the two
one-byte shape lengths, then the two counted ASCII shapes. The index is
zero-based in the existing export table.

The hosted loader reads both tables from the same opened image. It rejects
a recognized malformed table or an export index or signature that does
not match that image. See the [published profile format](../../disVM/native/terminal/UNIBUS-SERVER-LOAD-PROFILE.md#compiled-types)
and [two-VM example](../../disVM/examples/remote-scalar/STYX.md#call-with-three-arguments).


## Import types

An image with a Dis linkage descriptor table uses the marker
`STYXCS2!`. It contains the same terminated export section followed
by an import section. Each import record starts with a big-endian
32-bit linkage group number, followed by the same record structure as
an export. In the import section the index identifies the slot inside
the group. Both numbers are zero-based in the existing Dis linkage
table. Records are sorted by group and slot. Unsupported shapes can be
omitted. A group number of `0xffffffff` ends the import section and the
image. Each section has its own 65536-byte limit.

The loader checks import slots and signatures against the decoded
linkage table before admitting the image. For a mounted `load`, the
client compares the shape of the exact local import with the shape
offered by the provider when both are present. Identical name and
32-bit signature remain required. Existing images without import
shapes still use the original check for the existing gateway profiles.
See the [two-VM mismatch case](../../disVM/examples/remote-scalar/STYX.md#call-with-three-arguments).


## Experimental managed type metadata

Build both images with `-D G` to inspect the expanded format. The compiler
writes `s` for `string`, `a[T]` for an array of elements of type `T`, and
`r[...]` with field shapes for references to untagged, non-polymorphic ADTs.
The existing depth and length limits apply to tuples and nested elements.
Recursive shapes that exceed those limits are omitted.

DisVM validates these shapes when reading an image. The remote gateway
continues to admit the supported scalar and reference call profiles.
Compilation without `-D G` preserves the existing set of types.

## Named ADT fields

Add `N` to the compiler's debug-letter option to retain field names for
the supported reference positions. The runnable FlashVM example uses
`-D RGN` with the hosted 64-bit compiler. This option uses the marker
`STYXCS3!`, followed by the existing export and import sections. Emit
the import terminator even when there are no import records. An optional
[ADT field-name table](../../lib/styxrpc/REF_NAMES.md#wire-format) consumes
the remainder of the image after that terminator.

The compiler visits the resolved ADT fields in the same order used to
construct the positional shape. An export with a supported name map can
carry up to eight direct fields per ref site, with at most 63 UTF-8 bytes
per field name. If one name or the available table capacity prevents a
complete map, the export retains its positional schema.

DisVM checks the complete extra section against the compiled export order,
signatures and shapes. A live owner reads the names from that same loaded
instance and publishes matching callable exports in `.ref-names`. Use the
new hosted loader for `STYXCS3!` images. For a previous hosted loader,
compile without `N` to retain its known `STYXCS1!` or `STYXCS2!` marker.
Existing positional images load in the updated runtime. The call frames
and shape signatures stay compatible with positional peers.
[Example and build command](../../lib/styxrpc/examples/disvm/LIVE_STAGE.md#named-adt-calls)
