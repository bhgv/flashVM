# Public interfaces in compiled Dis modules

[Русский](DIS_INTERFACE.ru.md) · [Hosted module trees](MODULES.md) · [Runnable example](examples/disvm/embedded-interface/README.md)

The hosted 64-bit Limbo compiler retains the public `Name: module { … };` declaration in the implementing `.dis` by default. The declaration preserves Limbo types, constants, variables, methods, exceptions and their source syntax. A bounded name index lets a caller find a declaration and read supported evaluated constants. DisVM reads this data from the same image it loaded. A Styx client can read a copy of the same data from the held generation, or inspect an opened image before deciding to load it.

The implementation and public declaration travel together. The declaration can refer to other modules, such as `Sys->FD`. Supply those declarations when compiling the caller. A supported dependency can supply its own compiled interface. In a Limbo caller `include "catalogue.dis"` supplies the static type `Catalogue`, and ordinary `load Catalogue path` checks the compiled name and signatures. A C or AS2 caller can inspect the index at runtime. Call admission still uses the compiled interface and the existing RPC profiles, including their limits on shapes and argument/result types. Reflection carries neither current variable values nor a callable RPC capability.

## Choose the correct source

| Source | Operation | Lifetime |
| --- | --- | --- |
| Memory containing a compiled image | [`styxrpc_dis_info_image`](reference/dis_info_image.md) | Owned decoded copy, independent of the input |
| Open image or description on a Styx VFS | [`styxrpc_module_info_file_until`](reference/module_info_file_until.md) | Copy; keep the opened file unchanged during the operation |
| Held module directory on a Styx VFS | [`styxrpc_module_info_at_until`](reference/module_info_at_until.md) | Copy of the exact directory's description |
| C callback module offered to a DisVM or FlashVM peer | [`styxrpc_module_set_info`](reference/module_set_info.md) | Module owns a copy; configure it before serving |

Use [`styxrpc_dis_info_parse`](reference/dis_info_parse.md) to validate the bytes of a metadata file. Use [`styxrpc_dis_info_find`](reference/dis_info_find.md) for an exact case-sensitive lookup, or [`styxrpc_dis_info_next`](reference/dis_info_next.md) with a copy of the index cursor to enumerate. Each string or source fragment is a counted UTF-8 view. Copy a fragment before releasing its owner.

## Image and Styx formats

One zlib-wrapped DEFLATE stream follows the export and import tables. Two 32-bit big-endian lengths before the stream give the expanded field-name table size and public description size. After the stream are a 32-bit big-endian stored size and the eight ASCII bytes `DISMETA1`. The stored size counts both expanded length fields and the stream. The stream must consume all its input and produce exactly the declared extent. [Compression codec](reference/dis_metadata_unpack.md) · [Footer reader](reference/dis_info_tail.md)

The expanded public description appear at `.module-info` in a published module directory. The node has mode `0444`, a fixed byte length, and ordinary positioned reads. A legacy directory can omit the node. A live request fid from [`styxrpc_module_live_open_until`](reference/module_live_open_until.md) keeps its generation available for a new child walk. A subsequent path replacement leaves that generation's declaration unchanged. Close the directory and request when finished. The returned description copy can outlive both.

| Position in the description | Field |
| --- | --- |
| 0 | Four ASCII bytes `DIM1` |
| 4 | Unsigned 32-bit source length |
| 8 | Unsigned 16-bit module name length |
| 10 | Counted module name, followed by the public declaration, followed by symbol entries to the end |

Each symbol starts with two one-byte codes, a 16-bit name length, and four 32-bit fields for source offset, source span, value length and compiled function signature. The signature field is zero for other kinds. The exact name and optional value follow, with no terminators. Offsets are relative to the start of the declaration. Integers in the layout are unsigned big-endian. The compiler preserves the whole block's text. An entry for a qualified ADT member such as `Entry.Initial` can point to the containing ADT declaration.

| Kind | Meaning |
| --- | --- |
| `c`, `t`, `f`, `v`, `e` | Constant, type, function, variable/field, exception |
| Value type `i`, `b`, `y` | Signed 32-bit int, signed 64-bit big, unsigned byte in decimal text |
| Value type `f`, `s` | Finite real in decimal text, counted UTF-8 string |
| Value type zero | No scalar value is included. The declaration text remains available. |

The maximum description is 256 KiB (262144 bytes), with at most 1024 indexed names. Module names have at most 63 bytes and qualified names at most 255 bytes. The reader checks extents, UTF-8, symbol kinds and numeric text grammar. Typed consumers check conversion ranges. The decoder validates the description format. The Limbo compiler separately checks the source declarations when including an image, and the Dis linker separately checks callable signatures when binding. [Wire constants and layouts](include/styxrpc/dis_interface.h) · [Decoder](protocol/dis_interface.c)

## Fetch from a provider

[`styxrpc-fetch-interface`](reference/fetch_interface.md) writes readable Limbo source or a raw `.module-info` ready for a Limbo `include`. [DisVM](https://github.com/bhgv/flashVM/blob/master/disVM/COMPILED-INTERFACES.md) publishes its live generation descriptions. FlashVM can attach a checked description to a published object. C providers use [`styxrpc_module_set_info`](reference/module_set_info.md). [Paired example](examples/disvm/embedded-interface/README.md)
