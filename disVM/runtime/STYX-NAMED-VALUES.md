# Typed Limbo values on a named StyxRPC channel

[Русский](STYX-NAMED-VALUES.ru.md) · [Transport declarations](../module/styxnamed.m) · [Value declarations](../module/styxvalue.m) · [Wire protocol](../../lib/styxrpc/reference/named_channel.md)

Typed byte carriers use [Styxnamed.pack](styx-named-api/pack.md) / [Styxnamed.unpack](styx-named-api/unpack.md).

[Table access](STYX-NAMED-TABLE.md) exposes shared members through dotted and indexed selectors.

Use [Table.capture](styx-named-api/table_capture.md) to transmit a live path with typed keys from Limbo. [Cell.at](styx-named-api/at.md) appends keys with decimal coercion. The same named channel carries projected leases from ActionScript.

A channel in the paired namespace carries different types in successive
messages. In an application, include `sys.m` and `styxnamed.m`. The latter
includes the value and module-reference definitions. Load `styxnamed.dis`, call its `init()`, then
open a name such as `/jobs` with `open()`. To queue complete messages,
use [`openbuffered(path, slots)`](styx-named-api/openbuffered.md). Both
participants specify the same capacity. A queued reference stays valid
through adoption even if the sending port and original cell fid close. The typed methods use the installed
`styxvalue.dis` and DisVM's Math module. A program using the codec directly
loads `Styxvalue` and calls its own `init()`.

`Message.Data` carries `Value.Numeric` (binary64), `Textual` (counted
UTF-8/WTF-8 bytes), `Logical`, `Nullval`, `Undefinedval`, or `Graph`. Use
`Styxvalue.text(s)` to wrap a Limbo string. `Textual` preserves embedded zero
bytes. `Message.Shared` carries a live cell lease. A typed receive attaches it
before returning. `Message.Intrefdata` carries the original legacy descriptor.
If its issuer is mounted, pass the bytes and the issuer's mount to
[Styxintref.accept](../module/styxintref.m).

Use `shareval` to publish a cell and `sendval(ref Message.Shared(cell))`
to forward it. `cell.getval()` and `cell.setval(value)` operate on the
current value regardless of its type. Close an owned lease with `cell.close()`.
Keep operations on one port or cell fid serialized. A send waits for a
queue slot or a matching reader.
The old byte-oriented `send`, `recv`, `get`, and `set` remain available.

`Message.Modref` carries a [Styxmodref](STYX-MODULE-REFS.md) handle to an
exact Int32 export owned by either VM. Send `ref Message.Modref(cell)` and
read the returned `reference` field after matching that variant.
The adapter loads `styxmodref.dis` only when handling this variant.
Rebuild compiled Limbo callers of `sendval` or `recvval` with the
updated `styxnamed.m` so their `Message` type signatures match. The
raw channel methods and wire tags keep their existing contracts.

Use [Styxfield](STYX-NATIVE-FIELDS.md) to expose a native Limbo Int32 field as a `Message.Modref`.

## Byte frames

A byte frame is the encoded form of one port message. In Limbo,
[`Port.send`](styx-named-api/port_send.md) accepts an `array of byte`
and [`Port.recv`](styx-named-api/port_recv.md) returns it. For text,
the first byte is the `Styxnamed->Text` tag (4), followed by the
text's bytes. `"OK"` is therefore the three-byte frame
`[4, 79, 75]`. Styx transfers the message extent separately.

Use `sendval` and `recvval` for normal Limbo application code.
`sendval` packs the `Message` and sends the frame. `recvval` takes
the frame, decodes it and attaches any live references in the message.

```limbo
# named and codec are initialized Styxnamed and Styxvalue modules.
# Message is imported from named. One FIFO slot allows this round trip on one port.
port := named->openbuffered("/demo", 1);
port.sendval(ref Message.Data(codec->text("OK")));
wire := port.recv();         # array of byte with bytes 4, 79, 75.
port.send(wire);             # Send the same bytes back through the FIFO.
decoded := port.recvval();   # Message.Data, with the typed text in decoded's Data case.
port.close();
```

ActionScript's [`vfs.chan(...).send/recv`](../../flashVM/doc/STYX_RPC_NAMED_CHANNEL.md)
already uses values. Bytes are visible when you explicitly call
[`vfs.packVal`](../../flashVM/doc/STYX_RPC_PACK_VAL.md) and
[`vfs.unpackVal`](../../flashVM/doc/STYX_RPC_UNPACK_VAL.md), or when
a compiled RPC method explicitly uses `array of byte`. Ordinary
file I/O also takes bytes and does not add a Styxnamed message tag.

[Runnable byte and FIFO example](../../lib/styxrpc/tests/flashvm/NAMED_BUFFER.md)

## Graph contents

`Value.Graph` carries a checked FVMG envelope. Forward it unchanged to
retain the original FlashVM graph metadata. `inspect` exposes portable
own-data records in FVMG versions 8 and 9. It supports native tables,
standard Objects and sparse Arrays with integer logical lengths. Nodes
are addressed by `Value.Link(index)`. Multiple edges may use one index,
and a node can link to itself. Numeric slots and string fields are
distinct on a native table. `inspect` returns nil for unsupported graph
profiles.

`build` writes reachable data as FVMG v8. Supply unique field names and sparse keys. Arrays retain their length, holes and indexed values.
Rebuilt records carry their own data. Prototypes, user methods, watchers,
custom accessors, attributes and native resources are outside this data
view. The standard Array length accessor is included for rebuilt Arrays.

## Executable scenario

The [Limbo test application](../../lib/styxrpc/tests/flashvm/typed_pair.b)
and [ActionScript source](../../lib/styxrpc/tests/flashvm/typed_pair.as) use the regular
paired executables. To compile and run them, use the
[paired test command](STYX-CHANNEL.md#acceptance) with `--typed`.
The expected marker is `PASS native typed RPC paired VMs`. Run with
`--tcp` to use the loopback TCP path and with `--jit` to enable JIT.

## Revision-checked edits

Use [Cell.sample](styx-named-api/sample.md) to read a frame and its revision. [Cell.commit](styx-named-api/commit.md) applies the edited frame while its revision still matches. Zero signals a conflict. Take a fresh sample before making another edit. Limbo can use these methods to work on a [shared Array or Object](../../flashVM/doc/STYX_RPC_NAMED_MEMBERS.md) with FlashVM.

## Reference

- Transport and leases — [openbuffered](styx-named-api/openbuffered.md), [send](styx-named-api/port_send.md), [recv](styx-named-api/port_recv.md), [sendval](styx-named-api/sendval.md), [recvval](styx-named-api/recvval.md), [shareval](styx-named-api/shareval.md), [getval](styx-named-api/getval.md), [setval](styx-named-api/setval.md).
- Codec — [init](styx-named-api/value_init.md), [text](styx-named-api/text.md), [encode](styx-named-api/encode.md), [decode](styx-named-api/decode.md), [inspect](styx-named-api/inspect.md), [build](styx-named-api/build.md).

## Mixed graph with live slots

`Port.recvval()` returns `Message.Structure(snapshot, attachments)`
for a structured message. `snapshot` is a portable graph with links and
`Undefinedval` placeholders. Each `Attachment.Shared` or
`Attachment.Modref` carries a typed key path and an independent live
reference. `NumericKey` selects an index and `TextKey` selects a name.
Use the attached `Cell` to access that slot. Pass the message to
`Port.sendval()` to forward its graph and references. Close each
retained lease after its last use.
[Exact path mapping](../../lib/styxrpc/tests/flashvm/named-field_compound.b) ·
[Wire format](../../lib/styxrpc/reference/named_channel.md#structured-graph-with-live-slots)

[View a structured message as a Table](styx-named-api/project.md)

For a mutable graph before publication, create a local [Styxnamed.newtable](styx-named-api/newtable.md). A structured view follows aliases and cycles to the same live slot.

[packrecord](styx-named-api/packrecord.md) · [unpackrecord](styx-named-api/unpackrecord.md) · [dropcarrier](styx-named-api/dropcarrier.md) · [packlegacy](styx-named-api/packlegacy.md) · [unpacklegacy](styx-named-api/unpacklegacy.md)

The module-level [typeof](styx-named-api/typeof.md) reports a selected Table slot type.
