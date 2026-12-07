# Typed Limbo values on a named StyxRPC channel

Since 0.2015 `Styxnamed.open` accepts a private token and joins the same FIFO as ActionScript `new Channel(token)`. [ActionScript and Limbo exchange](../../lib/styxrpc/tests/flashvm/PRIVATE_CHANNEL.md).

[Русский](STYX-NAMED-VALUES.ru.md) · [Transport declarations](../module/styxnamed.m) · [Value declarations](../module/styxvalue.m) · [Wire protocol](../../lib/styxrpc/reference/named_channel.md)

Typed byte carriers use [Styxnamed.pack](styx-named-api/pack.md) / [Styxnamed.unpack](styx-named-api/unpack.md).

[Table access](STYX-NAMED-TABLE.md) exposes shared members through dotted and indexed selectors.

Use [Table.capture](styx-named-api/table_capture.md) to transmit a live path with typed keys from Limbo. [Cell.at](styx-named-api/at.md) appends keys with decimal coercion. The same named channel carries projected leases from ActionScript.

A channel in the paired namespace carries different types in successive
messages. Include `sys.m` and `styxnamed.m`, load `styxnamed.dis` and
call `init()`. Open a rendezvous with [`open(path)`](styx-named-api/open.md).
For a FIFO, call [`openrecord`](styx-named-api/openrecord.md) with `path`, `slots` and `Styxnamed->MixedRecords`
with `slots` from 1–8. The sender and receiver use
the same name and capacity. A queued reference stays valid through
adoption after the sender closes its port and original cell fid.

`RecordMessage` is a pick ADT. Its scalar variants carry ordinary
Limbo values. `Reference` carries a live Table view. Use `shareval`
and `cell.view()` to acquire such a view, or project a
[Styxmodref](STYX-MODULE-REFS.md) export with `project`. `Typed` carries
a [graph or collection](#mixed-graph-with-live-slots), `Framed` carries
a complete S-record and `Bytes` carries its body. Serialize operations
on one port or cell fid. A send waits for a queue slot or a reader. A recv
waits for a frame. The runtime parks the native read until readiness or
cancellation. Other guest processes continue using their own fids.

## Byte frames

For one message, `send` creates the envelope when given a typed value
or body, or forwards an existing record. `recv()` returns a decoded
value on a mixed port. Pass `Styxnamed->RawRecords` to inspect the
complete record or `Styxnamed->ByteRecords` to inspect its body.

```limbo
# named is initialized and RecordMessage is imported from it.
port := named->openrecord("/demo", 1, Styxnamed->MixedRecords);
port.send(ref RecordMessage.Textval("OK"));
wire := port.recv(Styxnamed->RawRecords);
port.send(wire);
decoded := port.recv();
port.close();
```

`wire` is a `Framed` value with the original CRC and tag.
`decoded` is `Textval("OK")`. See [RecordPort.send](styx-named-api/record_send.md)
and [RecordPort.recv](styx-named-api/record_recv.md).

Wrap graphs and vectors in `RecordMessage.Typed`. Use `RawRecords` to inspect
the complete frame or `ByteRecords` to inspect the body.
[Styxnamed.stats](styx-named-api/stats.md) samples the running registry.

[Runnable byte and FIFO example](../../lib/styxrpc/tests/flashvm/NAMED_BUFFER.md)

## Native byte channels

Load Styxnamed and import `RecordMessage` from that instance.
A `chan of array of byte` accepts the same `send(value [, mode])` and
`recv([mode])` as a named port. The compiler picks the value variant
and preserves the native channel identity. `recv()` returns a typed
pick. `RawRecords` and `ByteRecords` expose the record and body.
The operators `<-=` and `<-` operate on the native byte array.

```limbo
RecordMessage: import named;
channel := chan[1] of array of byte;
channel.send(big 9007199254740993);
value := channel.recv();
```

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

- Transport and leases — [open](styx-named-api/open.md), [send](styx-named-api/record_send.md), [recv](styx-named-api/record_recv.md), [shareval](styx-named-api/shareval.md), [getval](styx-named-api/getval.md), [setval](styx-named-api/setval.md).
- Codec — [init](styx-named-api/value_init.md), [text](styx-named-api/text.md), [encode](styx-named-api/encode.md), [decode](styx-named-api/decode.md), [inspect](styx-named-api/inspect.md), [build](styx-named-api/build.md).

## Mixed graph with live slots

`RecordPort.recv()` returns the `Typed` variant with
`Message.Structure(snapshot, attachments)` for a structured message. `snapshot` is a portable graph with links and
`Undefinedval` placeholders. Each `Attachment.Shared` or
`Attachment.Modref` carries a typed key path and an independent live
reference. `NumericKey` selects an index and `TextKey` selects a name.
Use the attached `Cell` to access that slot. Pass the message to
`RecordPort.send(ref RecordMessage.Typed(message))` to forward its graph and references. Close each
retained lease after its last use.
[Exact path mapping](../../lib/styxrpc/tests/flashvm/named-field_compound.b) ·
[Wire format](../../lib/styxrpc/reference/named_channel.md#structured-graph-with-live-slots)

[View a structured message as a Table](styx-named-api/project.md)

For a mutable graph before publication, create a local [Styxnamed.newtable](styx-named-api/newtable.md). A structured view follows aliases and cycles to the same live slot.

[pack](styx-named-api/pack.md) · [unpack](styx-named-api/unpack.md) · [dropcarrier](styx-named-api/dropcarrier.md)

The module-level [typeof](styx-named-api/typeof.md) reports a selected Table slot type.
