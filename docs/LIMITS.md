# Component limit register

[Русский](LIMITS.ru.md)

Record a new or changed limit at its enforcement site and in this register.
Include the value and units, the affected operation, the reason and the
result at the boundary. For wire and format limits, identify the field or
profile. For implementation budgets, record how to revise the budget and
exercise the boundary. Keep document capacity distinct from buffer, I/O
chunk and viewport sizes.

## Changes

| Date | Change | Basis and verification |
| --- | --- | --- |
| 2026-12-28 | Removed the 64 KiB AS3-to-ABC cutoff. Entry admission, dependency lookup and the parser now use the existing 2 MiB workspace budget per source. [Admission](../disVM/runtime/compiler_native.c) · [AS3 project](../disVM/compiler/abc_project.c) · [Parser](../fir/v1/compiler/source_capture.inc) | The cutoff was present before this change series. The 2 MiB value comes from the existing workspace reader and remains an implementation budget. Verified 128 KiB entry and dependency files with explicit and VFS-discovered sources, and the desktop build in interpreter and JIT modes. |
| 2026-12-28 | Removed the 64 KiB cap per StyxRPC VFS call. The caller supplies the buffer and the client splits the transfer by the fid's negotiated `iounit`. The requested byte positions must fit in the signed 64-bit offset range. [Range check](../lib/styxrpc/src/vfs_client.c) · [Styx I/O](../lib/styx/client/io.c) | The native 9P test reads and writes 1 MiB plus 17 bytes per call at and beyond 48 GiB in a sparse file. It checks both positional APIs, EOF and overflow rejection. [Test](../lib/styxrpc/tests/vfs_large_wire.c) |
| 2026-12-28 | MTL export: a caller-selected max_bytes output cap in bytes, including 14 bytes for the empty library comment. [Enforcement](../common/modelio/src/mtl_write.c) | No fixed library cap. Two passes, exact allocation, LIMIT if insufficient. [Test](../common/modelio/tests/mtl_write_test.c) checks exact/one-byte-short cap and unchanged results. |

## Limits to review

| Component | Current limit and enforcement |
| --- | --- |
| FlashVM text and editor | A single `TextField` holds 4,096 Unicode scalars, 8,192 UTF-16 units or 16,384 UTF-8 bytes. HTML markup has a separate 64 KiB budget. IDE documents hold 1,048,576 characters, with 16 open document owners, 65,536 characters per highlighting snapshot and a 64 KiB clipboard payload. [Text](../flashVM/src/standard/text_constants.h) · [HTML](../flashVM/src/standard/text_html.hpp) · [Document](../ide/dis/idecore.m) · [Workspace](../ide/dis/bridge/ideworkspace.m) · [Highlighting](../ide/dis/bridge/idesyntax.m) · [Clipboard](../ide/dis/bridge/idedeskclip.m) |
| Compilers | AS3 uses 2 MiB per file, 128 project inputs and an 8 MiB aggregate budget for editor overrides. Artifacts and debug results each have a separate 2 MiB budget. The debug index hex-encodes source bytes. The numeric frontend and expanded AVM1 source still use 64 KiB. Frame Actions accept 8,192 source bytes and emit up to 32,767 action bytes. [Project](../disVM/compiler/abc_project.c) · [Overrides](../disVM/runtime/compiler_workspace.inc) · [Numeric frontend](../fir/v1/compiler/source_capture.inc) · [AVM1 includes](../disVM/runtime/compiler_avm1_include.c) · [Compiler contract](../disVM/module/fircompiler.m) |
| FlashVM JIT and format | The JIT limits a compilation to 65,536 action blocks and its cache to 256 entries and 32 MiB of emitted code. Unaccepted methods can use the interpreter. Operations such as `ByteArray.writeUTF` have a 65,535-byte limit from their unsigned 16-bit length field. [JIT](../flashVM/src/jit/constants.h) · [ABC dispatch](../flashVM/src/avm2/native.cpp) · [UTF field](../flashVM/src/avm2/byte_array_ids.h) |
| DisVM hosted limits | A module image holds up to 8 MiB minus one byte. Its store has 128 names, 512 versions and a 64 MiB image budget. The UI bridge has 1,024 text bytes per message and 32 pending messages per direction, with another 64 at the client. A 64 KiB native read or write chunk applies to one call. [Image](../disVM/include/disvm/module_image.h) · [Store](../disVM/include/disvm/module_store.h) · [UI](../disVM/include/disvm/ui_message.h) · [Client](../disVM/include/disvm/ui_client.h) · [Read](../disVM/runtime/read_sys.c) · [Write](../disVM/runtime/write_sys.c) |
| UniBus | S-record bodies hold up to 16 MiB. The base slot is 1,024 bytes, with optional slots negotiated from 256 bytes to 64 KiB. A batch handles up to 64 slots. S-media stores 768 bytes per fragment and up to 4,096 fragments per object. A larger file uses multiple objects. [Records](../lib/libunibus/include/flashvm/srecord.h) · [Slots](../lib/libunibus/include/flashvm/sslot.h) · [S-media](../lib/libunibus/include/flashvm/smedia.h) |
| Styx and 9P | The ordinary hosted implementation negotiates `msize` from 256 bytes to positive `INT_MAX`. Optional traversal has a 64 KiB message limit and depth 128. One base `Twalk` carries up to 16 elements. Files and longer paths can use multiple messages. [Negotiation](../lib/styx/vendor/inferno/include/styxmsize.h) · [Traversal](../lib/styx/client/mux.h) · [Depth](../lib/styx/walk/walk.h) · [Twalk](../lib/styx/include/styx/fcall.h) |
| Styx P9MX v1 | One data frame carries up to 1,024 bytes. Hosted DisVM TCP mount and serve use a fixed 64 KiB queue per direction and lane. The mux implementation admits queue capacities and peer credit up to 1 MiB per lane. Large Styx messages are fragmented across frames. The peer credits the receive window as it consumes data. [Frame](../lib/styx/remote_phy/mux/internal.h) · [Credit](../lib/styx/remote_phy/mux/pump.c) · [Mount](../disVM/runtime/terminal_launch/mount.c) · [Serve](../disVM/runtime/terminal_launch/serve.c) |
| Standalone Styx variants | listyx2 defines `MSGMAX` as 8,192 bytes, or 512 with `SMALL_MEM`, and uses `max_msg_len` in server negotiation. LuOS9p for ESP8266 defines `MSGMAX` as 512 bytes. [listyx2](https://github.com/bhgv/listyx2-9p-C-lib-and-plugins/blob/02eebca713891d5f509f3b02635b91553fa4a1c6/libstyx/styxserver.h) · [LuOS9p](https://github.com/bhgv/LuOS9p-ESP8266/blob/1dba88775400a4a16e895406bc8dba2b8f7b33bd/modules/styx/libstyx/styxserver.h) |
| StyxRPC scalar and typed profiles | The basic scalar frame holds 32 bytes. A typed call record allows eight scalar cells and tuple nesting of four. The mounted interface has 16 exports and names up to 48 bytes. [Scalar](../lib/styxrpc/include/styxrpc/rpc.h) · [Record](../lib/styxrpc/protocol/call_record.h) · [Exports](../lib/styxrpc/protocol/scalar_verify.h) |
| StyxRPC managed and named data | A managed record is at most 64 KiB, a list at most 2,048 nodes and a graph at most 256 keys. A named value occupies up to 64 KiB including its tag, and the typed byte-array carrier holds up to 8,192 entries. The reference index is encoded in one byte. [Managed](../lib/styxrpc/include/styxrpc/managed.h) · [Graph](../lib/styxrpc/include/styxrpc/graph.h) · [Named cell](../lib/styxrpc/include/styxrpc/named_cell.h) |
| StyxRPC interactive profiles | Live strings and UniBus Terminal text can hold up to 1,024 bytes. A leased channel group allows eight slots per queue and an exchange root allows eight simultaneous ports. [Live string](../lib/styxrpc/include/styxrpc/live_variable.h) · [Terminal](../lib/styxrpc/include/styxrpc/unibus_terminal.h) · [Channel group](../lib/styxrpc/include/styxrpc/channel_group.h) · [Ports](../lib/styxrpc/include/styxrpc/messages.h) |

The inspected repositories contain the hosted, native, paired and
standalone variants listed above. An independent source tree named
StyxVM was not found there. Add limits identified by later review and
include their enforcement sites.
