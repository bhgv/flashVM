# Unified UniBus S-records

[Русский](UNIBUS_SRECORD.ru.md) · [UniBus architecture](../../docs/UNIBUS.md#file-facade-and-framing--файловый-фасад-и-s-записи)

FlashVM, DisVM and the C SDK use the same binary framing across named
ports, native byte channels, RPC calls, launch requests and the default exchange. Named-port participants
use complete nested records and agree on FIFO capacity.

## Size, CRC, tag and body

```text
[CRC5 and width: 1 byte][L: 1–8 bytes][record CRC: 1/2/4 bytes][tag ID][body]
```

| Field | Binary representation |
| --- | --- |
| First byte | Bits 7–3 hold CRC5. Bits 2–0 hold the number of length bytes minus one. |
| Length `L` | Minimal 1–8-byte unsigned number, most significant byte first. Leading zero bytes are invalid. `L` counts all bytes after the length field, including the record CRC, tag and body. The full wire size is `1 + length field width + L`. |
| Record CRC | Checksum over the exact bytes of the **encoded tag and body**. Stored in full, most significant byte first. Its width follows from `L`. |
| Tag ID | Canonical nonnegative [S-record integer](SRECORD.md#integers) up to `0xffffffff`. Tag 0 remains reserved for services. Other IDs resolve through the schema bindings for that direction and namespace. |
| Body | Arbitrary bytes, including an empty sequence. The tag's schema determines how to interpret the body, including the positions and order of nested records. |

CRC5 uses the parameters of the [packet ordinal prefix](../../disVM/native/terminal/order/README.md#exact-wire-format--точный-формат).
The polynomial is `0x05` (`x⁵ + x² + 1`), with initial register and final
XOR both `0x1f`. Feed exactly the three width bits and then the bytes of
`L`, most significant bit first, with no reflection or padding. The
decoder checks CRC5, canonical length and channel limits before allocating
from `L`. Once all bytes arrive, it verifies the record CRC, reads the
tag and delivers the body. Truncated or corrupt records are rejected. The
transport establishes the next boundary.

## Record CRC width

| Length `L` | Width | Algorithm | Polynomial | Initial value | Final XOR | Input and output reflected |
| --- | --- | --- | --- | --- | --- | --- |
| Through 31 bytes | 1 byte | CRC-8/SAE-J1850 | `0x1d` | `0xff` | `0xff` | No |
| 32–4095 bytes | 2 bytes | CRC-16/IBM-3740 | `0x1021` | `0xffff` | `0x0000` | No |
| From 4096 bytes | 4 bytes | CRC-32C | `0x1edc6f41` | `0xffffffff` | `0xffffffff` | Yes |

The respective check values for ASCII `123456789` are `4b`, `29b1` and
`e3069283`. See the [CRC catalogue](https://reveng.sourceforge.io/crc-catalogue/all.htm)
for algorithm parameters.

The CRC width is itself part of `L`. The writer picks the shortest valid
width. For `N` bytes of encoded tag and body, use one byte when `N ≤ 30`,
two when `31 ≤ N ≤ 4093` and four when `N ≥ 4094`. Set
`L = N + CRC width`. The canonical stream therefore jumps from `L = 31`
to `L = 33` and from `L = 4095` to `L = 4098`. The reader rejects
lengths `0`, `1`, `32`, `4096` and `4097`, and values outside the
channel's limit or the counter's range.

## Nested records

A container body can hold one or more complete S-records. The outer CRC covers
those bytes as part of the body. Each nested record includes its own CRC5
prefix, length, CRC, tag and body. The schema defines where a nested sequence
starts and in which namespace to resolve its tags. In a sequence schema the
records are adjacent, with each boundary found from that record's own length.
An opaque byte body remains opaque even if some bytes resemble a record header.

For example, a sample namespace uses tag 1 for text, tag 2 for empty byte data
and tag 3 for a sequence of records. These are local IDs for the example.
A complete record for the text `OK` is `e0 04 2b 81 4f 4b`; the empty byte
data record is `10 02 27 82`. They are both inside the following record with
`L = 12`, CRC `0b` and encoded tag `83`.

```text
88 0c 0b 83 e0 04 2b 81 4f 4b 10 02 27 82
```

## Inspection views

| Operation | `SRecord` | `SRecordData` |
| --- | --- | --- |
| `[idx]`, `length` | All bytes starting at the CRC5 prefix, and their count. | Body bytes starting just after the tag, and their count. |
| `recordLength`, `crc5`, `crc`, `crcWidth`, `tagId` | The field `L`, both checksums, the record CRC width and the numeric tag ID. | The same properties when obtained from a record. Standalone byte data has no framing yet. |
| `typeName` | The textual schema ID from that direction's tag bindings. An unknown tag has no name. | The same record's schema name, or `SRecordData` for standalone bytes. |
| `data()` | The body as an `SRecordData` view. | The body view itself. |
| `nested()` | Direct children in wire order. Each is a complete `SRecord` with the same inspection operations. | The same child list when the body's schema is known. |

The views are read-only. Indices are zero-based and return a number from 0 to
255. `nested()` returns an empty list for opaque byte data, unknown schemas
and schemas without nested records. When the schema declares nested records, a
damaged or truncated child raises an error instead of yielding a partial list.

For the example record, `record.length` is 14, `record.recordLength` is
12 and `record.data().length` is 10. The first element of
`record.nested()` has tag 1 and body bytes `4f 4b`.

## One send and one recv

On a sender, `chan.send(value)` chooses the encoding using the argument's
type. Ordinary typed values use their own schemas. `SRecordData` carries
a ready-made body. Framing uses its original schema tag when extracted
from a record or tag 12 for standalone bytes. An explicit
`SRecord` is sent as a complete validated record when its bindings match the
outgoing tag namespace. The channel does not wrap a complete record again.

`recv()` decodes the message by its tag. `channel.SRECORD` returns the
complete frame. `channel.SRECORD_DATA` returns its body with the
original tag. Limbo offers `recv(RawRecords)` and `recv(ByteRecords)`
for one call. Unbound tags remain inspectable as complete frames.
On FlashVM send, the same flags accept a matching view or a dense
Array of its bytes. Without a flag, `send` uses the argument's type.

A native Limbo `chan of array of byte` also supports
`send(value [, mode])` and `recv([mode])` after importing `RecordMessage`.
For explicit packing use [Styxnamed.pack](../../disVM/runtime/styx-named-api/pack.md)
or [vfs.pack](STYX_RPC_PACK_VAL.md). The flag chooses a full `SRecord`
or an `SRecordData` view with the original tag. Both views can go
through ordinary `send` or be unpacked for inspection.

## Opening a port

| Participant | Open | Send and receive |
| --- | --- | --- |
| ActionScript | `vfs.chan(path [, slots [, mode]])` | `port.send(value [, flags])`, `port.recv([flags])`. |
| Limbo | `named->open(path)` or `named->openrecord(path, slots, MixedRecords)` | `port.send(message [, mode])` and `port.recv([mode])` use `RecordMessage`. |
| C SDK | [`styxrpc_named_open_srecord_until`](../../lib/styxrpc/reference/named_open_srecord_until.md) | `styxrpc_named_send` and `styxrpc_named_recv` transfer one complete record. [`fvm_sunified_write`](../../lib/libunibus/docs/reference/fvm_sunified_write.md) and [`styxrpc_named_srecord_read`](../../lib/styxrpc/reference/named_srecord_read.md) encode and verify it. |

Zero slots select a rendezvous. With one to eight slots, each complete
frame uses one slot. This transport caps the whole frame at 65,536 bytes
including the header. Receive modes are local to each participant.
Slot counts must match.

In ActionScript `vfs.srecordData([0, 255])` constructs a byte body.
`vfs.srecord(wire)` verifies a complete record from a byte array.
`vfs.srecord(tag, body)` builds a record from a numeric tag and body.
The `bytes()` method returns an independent copy of the visible bytes.

In Limbo `named->recorddata(bytes)` creates a body and
`named->srecord(wire)` checks a complete record. Read a byte with
`view[i]` or `view.at(i)`. An extracted body exposes its
framing metadata through `data.origin`.

Built-in port schemas use tags 1–11 for Styxnamed values, 12 for
`SRecordData` and 13 for a sequence. Sequences can nest to depth 32.
The queue retains registered cells used by reference-bearing Styxnamed
messages, including messages inside a sequence. A received inspection
view owns a separate lease. Its body and children share that lease, so
they can be replayed after another recv or after the port closes. C SDK
callers can acquire the same lease before advancing the reader fid.
[Hold a C record](../../lib/styxrpc/reference/named_hold_record_until.md)

The [FlashVM and Limbo](../../lib/styxrpc/tests/flashvm/NAMED_BUFFER.md)
and [C SDK](../../lib/styxrpc/tests/flashvm/named_buffer_sdk.c) integration
tests exercise a typed value, a byte body and an already framed sequence.

## Nested typed containers

Open a port with `vfs.chan(path, slots)` in
ActionScript, `named->openrecord(path, slots, Styxnamed->MixedRecords)`
in Limbo, or [`styxrpc_named_open_srecord_until`](../../lib/styxrpc/reference/named_open_srecord_until.md)
in the C SDK. An ActionScript receive mode such as `"bytes"` or
`"srecord"` changes the local view of the same enrolled port.
Command 11 at `/.channels` takes one capacity byte from 0 to 8,
followed by the absolute path. Nested framing applies to every named port.

| Tag | Body |
| --- | --- |
| 14, `Vector` | 1–64 complete consecutive field records. |
| 15, `Structure` | One complete FVMG graph record (tag 1), then 1–64 pairs of full path and live reference records. |
| 16, `Path` | Typed selector keys. It uses the key layout of a [StyxRPC descriptor](../../lib/styxrpc/reference/named_cell.md) with the lease token omitted. |

Every child has its own length and CRC. In inspection mode, `nested()`
returns the child records in wire order, including each graph, path and
reference. The provider and VM check the typed fields before admitting
and reconstructing a container. A path carries no cell authority. The
paired reference carries the descriptor.

`send` preserves complete records byte for byte and frames an already
prepared body once. For a typed vector or structure, the encoder frames
each field before wrapping the container.
The existing value codecs preserve cycles, aliases and live slots.

## Typed byte carrier and default exchange

[Typed byte channels](STYX_RPC_BYTE_CHANNEL.md) and Limbo's
[`Styxnamed.pack`](../../disVM/runtime/styx-named-api/pack.md) /
[`Styxnamed.unpack`](../../disVM/runtime/styx-named-api/unpack.md) use
the same nested records on a `chan of array of byte`. The whole record is
limited to 8192 bytes. The registry holds named cell references when a
message uses them. The carrier then carries a tag 17 `CarrierTicket`
record with a 24-byte token. Redemption returns the original record
bytes and holds the references on a temporary fid while the receiver
opens independent leases. Each ticket can be taken once. The registry
bounds outstanding tickets to 128. If a Limbo sender abandons packed
bytes before sending, it can retire the ticket with `Styxnamed.dropcarrier`.
When FlashVM explicitly closes an owner-local queue, it retires tickets for
unread messages. Tickets already taken from the queue stay available to their
receivers. Final retirement of a duplex byte mailbox also retires unread tickets in both directions. Session teardown retires remaining tickets.

The [default exchange](STYX_RPC_DEFAULT.md) uses `styxrpc.srecord`
version 1 in both directions. Tag 18 `Int32` encodes
a signed 32-bit value as four bytes in network order. Existing scalar
kinds keep their API representations. The wire transport accommodates the S-record overhead for a full 16 KiB
text body.

A managed RPC `array of byte` uses one field of contiguous octets.
Its type is known from the signature. FlashVM presents the decoded
array as `SRecordData`. Other arrays retain their element schemas.

## Standard Limbo values

The mixed port's `RecordMessage` is a pick ADT. Its scalar cases are
`Byteval`, `Intval`, `Bigval`, `Realval`, `Textval`, `Boolval`,
`Nullval` and `Undefinedval`. The ordinary `send` and `recv` use them.

| Wire tag | Native Limbo type | Body |
| --- | --- | --- |
| 19 | `byte` | One unsigned byte |
| 18 | `int` | Four signed two's-complement bytes, most significant first |
| 20 | `big` | Eight signed two's-complement bytes, most significant first |
| 3, 4, 5, 6, 7 | `real`, `string`, Boolean, null, undefined | Existing scalar bodies |

FlashVM decodes byte and Int32 as `Number`. A signed Int64 uses a
`Number` through the binary64 safe integer range and an exact decimal
string outside that range. An input string whose counted bytes cannot
round-trip through a native Limbo string keeps its counted text value.

A live named cell or native module reference arrives as
`RecordMessage.Reference` with a `ref Table` target. The same `send`
accepts that view for forwarding. Use the module-level
[`typeof(view[key])`](../../disVM/runtime/styx-named-api/typeof.md) to get
the selected value's current type or the module export's declared type.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_sunified_write` | function | [include/flashvm/sunified.h:37](../include/flashvm/sunified.h#L37) |
<!-- source-links:end -->
