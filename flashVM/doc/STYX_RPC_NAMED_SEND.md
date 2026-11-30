# Named channel send(val [, flags])

[Русский](STYX_RPC_NAMED_SEND.ru.md) · [vfs.chan](STYX_RPC_NAMED_CHANNEL.md) · [Code](../src/styxrpc/session_named_values.cpp)

Use [ref on an already shared path](STYX_RPC_NAMED_PATH_REFS.md) to forward just its selected member.

A dense Array with explicit references can use the [mixed Array codec](STYX_RPC_NAMED_VECTOR.md).
An ordinary Object, Array or hybrid table can also contain explicit live
own slots at nested paths. FlashVM sends one graph copy with those exact
references attached. Shared objects and cycles within the copied graph
retain their identities. By-value fields can change independently on the
receiver. Assigning to an attached slot writes through to its issuer.

Pass `channel.COPY` to snapshot all nested slots by value. The optional
flag is a Number. Use 0 or omit it to keep explicit nested references.
`channel.COPY` refuses a top-level `ref`. A send waits for admission. The [wire format](../../lib/styxrpc/reference/named_channel.md#structured-graph-with-live-slots)
bounds a structured message to 64 live slots and 65,536 bytes.

The named port accepts an existing `SRecord` or `SRecordData` based on the argument type. With `channel.SRECORD` a dense Array can supply the complete record bytes. `channel.SRECORD_DATA` accepts a dense byte Array as a tag 12 body. The two view flags are mutually exclusive. The legacy profile accepts the tags its original format can carry.

```actionscript
var state = 7;
var payload = ["label", [ref state]];
var sent = port.send(payload); // Copy "label" and the arrays. Keep state live.
var copied = port.send(payload, channel.COPY); // Copy the current state too.
```

`port.send(val)` returns `undefined` once a reader accepts the message
or a free slot in a [buffered port](STYX_RPC_NAMED_CHANNEL.md) takes it.
A full buffer waits for a consumer. The queue owns any accepted shared
cell leases until their handoff to a reading fid or final port close. An ordinary variable supplies its current
value. Strings, numbers, Booleans, null and undefined use portable tags. Arrays,
tables and objects use the FlashVM graph codec, including supported shared
edges and cycles. One encoded frame may contain up to 65,536 bytes including
its type byte. Values without a graph encoding and oversized frames raise an
error before sending.

An explicit value snapshot samples supported live entries in the whole graph. These
include named cell bindings, published int/big/string module fields and transparent AS
aliases that terminate in own data or one of those cells. Other getters are
never invoked during capture. A missing own target or an unreadable shared
cell fails the send before the port admits it. The standalone
[serialization API](../include/flashvm/serialization.h) keeps its original policy.

The snapshot preserves cycles and shared object identities. Aliases to one
named StyxRPC cell are sampled once per graph, including when they arrived
on separate leases. Distinct cells are sampled separately. The received
entries contain plain values, so writing one cannot update the original
cell. A native table keeps its numeric indices and string names distinct.
The same snapshot rule applies when a graph becomes the value of a cell.

`port.send(ref counter)` shares a plain writable AS variable or own property
through a [libstyxrpc cell](../../lib/styxrpc/reference/named_cell.md).
On the first send the source slot attaches to the cell. Subsequent reads and
assignments at the source access its current value. The receiver can forward
the same cell with `ref`.
Assigning to a received name replaces its binding. Receive the reference
into an object field to assign to the shared cell. `port.send(ref [1, 2, 3])`
publishes a private literal cell.

Cells hold the same scalars and serializable object graphs as value messages.
Plain Arrays, Objects and hybrid tables support [direct live members](STYX_RPC_NAMED_MEMBERS.md).
Other supported graphs materialize a local snapshot. To publish an edited
snapshot, assign it through a field bound to the cell. To share a single field
of a local object, send it with `port.send(ref model.count)` or pass a computed
key with `port.send(ref rows[index])`. The slot must already exist as a writable
own data property, Array element, or native numeric table entry. Direct reads and assignments such as
`rows[index] = 42` then act on the shared cell through ordinary AS access. Custom accessors,
watched properties and values the graph codec refuses cannot be published.
Published module references forward within their issuing session.

```actionscript
var port = vfs.chan("/jobs");
var counter = 7;
var sent = port.send(ref counter); // Transfer the reference.
var current = counter; // Read the value as it stands at this point.
var released = port.delete();
```

The [receiver example](STYX_RPC_NAMED_RECV.md) reads and writes the
forwarded number. The [complete C and Limbo example](../../lib/styxrpc/examples/shared-cell/README.md)
shows the same lease lifetime and an explicitly cancelled assignment.
