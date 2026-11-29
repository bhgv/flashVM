# Direct members of shared Arrays, Objects and hybrid tables

[Русский](STYX_RPC_NAMED_MEMBERS.ru.md) · [send](STYX_RPC_NAMED_SEND.md) · [recv](STYX_RPC_NAMED_RECV.md) · [Implementation](../src/styxrpc/session_named_members.cpp)

Use a [named StyxRPC channel](STYX_RPC_NAMED_CHANNEL.md) to share an entire
ordinary Array, Object or hybrid table. The variable supplied with `ref` and the variable
that receives the reference both read the current data. Writing a direct
member updates the same cell. Its contents live in the issuing StyxRPC
registry while any participant holds a lease.

## Syntax and examples

Run the producer and consumer in separate execution tasks with access to the
same named channel. Build both ends with the current protocol.

```actionscript
// Producer
var port = vfs.chan("/jobs");
var values = [1, 2, 3];
var sent = port.send(ref values); // Publish the writable variable.
var completed = port.recv(); // Wait for the consumer's completion signal.
var third = values[2]; // 99
var ninth = values[8]; // 77
var count = values.length; // 9
var closed = port.delete();
```

```actionscript
// Consumer
var port = vfs.chan("/jobs");
var q = port.recv(); // Bind this name to the shared Array cell.
q[2] = 99; // Commit one existing index.
q[8] = 77; // Extend the shared logical length, leaving holes.
q = [4, 5, 6]; // Replace this name's binding locally.
var completed = port.send(true); // Let the producer observe the edits.
var closed = port.delete();
```

In AS2 View a named constructor creates an Object with an own field.

```actionscript
SharedConfig: adt {
    name: string;
};

var model = SharedConfig("ready");
var port = vfs.chan("/jobs");
var sent = port.send(ref model);
```

The other participant can use `var q = port.recv(); q.name = "done";`. An
ordinary `port.send(q)` sends the complete current graph by value.

## Hybrid tables

A hybrid table has separate numeric slots and named fields. The sender can
publish a native table populated in ActionScript or a [portable graph from Limbo](../../disVM/runtime/STYX-NAMED-TABLE.md).
In this example the peer sends a reference to a hybrid table with both
kinds of key.

```actionscript
var port = vfs.chan("/jobs");
var cell = port.recv(); // Retain the live table from the peer.
cell[2] = 19; // Write numeric slot 2 in the shared cell.
cell["2"] = "named"; // Write a separate field with the name "2".
var copied = port.send(cell); // Copy the current graph, including both entries.
var forwarded = port.send([ref cell[2], ref cell["2"]]); // Send two writable aliases.
var closed = port.delete();
```

The peer matches each send with a recv. Use a received alias in a member
binding to write through it. Assignment to the AS variable `cell` itself
replaces that local binding. A separately saved view, such as
`var items = cell.items`, still addresses the original cell.

## Supported operations

| Value | Direct reads | Direct writes |
| --- | --- | --- |
| Array with ordinary indexed data and standard length | `q[i]`, `q["2"]`, `q.length`. An absent index yields `undefined`. | Canonical indices 0 through 2,147,483,646. A write at or beyond the end extends length to index + 1. |
| Object with ordinary own data | `q.name` and `q[key]`. An absent field yields `undefined`. | Replace or add an own field. `__proto__` and `__constructor__` are reserved. |
| Hybrid table with ordinary own data | `q[2]` reads an index. `q["2"]` reads a named field. An absent member yields `undefined`. | Add or replace either kind of member, including sparse indices. |

The returned member view keeps its cell lease until it becomes unreachable.
It addresses the named cell through the original published variable or a
received binding. Another variable holding the original Array before its
publication can still hold that earlier local object. Arrays, Objects and hybrid tables support [live paths](STYX_RPC_NAMED_PATHS.md)
through the nested own data. Use `delete q.items[0]` to remove one own
slot without changing Array length. Deleting an absent own slot returns
false. AVM1 enumeration and [`fvm_object_enumerate`](../include/flashvm/property.h#L53) return current own keys.
A hybrid table enumerates Number keys and String keys separately.

Set `q.length` to an exact integer from 0 through 2,147,483,647. Shrinking
removes elements at and above the new length. Use the built-in Array
methods below. Install fresh live references in a mixed message before
sending it. An Array with
custom members or an Object with custom accessors retains snapshot behavior
when its graph can be serialized. Live hybrid indices range from 0 through
4,294,967,294. The Number 4,294,967,295 is refused as a live index. Its
decimal String can be a named field in a hybrid table. Other property
expressions use the usual AS conversion to a name. Array and Object keep
their canonical decimal index rules. Hybrid names are counted and exact.
Limbo uses the portable graph data and
cell operations. Native Limbo arrays remain fixed length.

## Array method calls

| Calls | Effect |
| --- | --- |
| `push`, `pop`, `shift`, `unshift`, `reverse`, `splice`, `sort`, `sortOn` | Run the standard method on one sample, then publish the result at that sample's revision. |
| `slice`, `concat`, `join`, `toString`, `toLocaleString` | Read one snapshot. Results are local values. |

```actionscript
var q = port.recv(); // The peer sends ref to an ordinary Array.
var length = q.push(7);
var removed = q.splice(1, 2, 8);
q.length = 2;
var deleted = delete q[0]; // Leave a hole without reducing length.
```

A mutating method and `delete` commit once. A revision change reports a
conflict to AS. The standard sort algorithm calls the comparator. StyxRPC never
restarts the sort after a conflict.
[Implementation](../src/styxrpc/session_named_member_ops.cpp) · [Runnable pair](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md)

## Confirmation and errors

Member reads decode a fresh cell frame. Each member assignment samples a
revision and frame, edits a private copy and conditionally commits the
complete updated frame. The shared service checks that revision under its
operation lock. A conflict causes a fresh sample and retry, up to eight
attempts total. A different field written before re-sampling is preserved.
A compound operation such as `q[i] = q[i] + 1` still has a separate read
and assignment. Multiple assignments have separate commits.

The frame limit is 65,536 bytes including the tag. Operations may block on
the session. A repeatedly conflicting write, invalid key, changed container
shape or broken connection reports an error. A write with an unknown
outcome after submission reports uncertainty. Read the current state before
deciding whether to repeat it. The [AS task cancellation contract](ASINC_CANCEL.md)
applies when a worker performs the operation.

For embedding, [`fvm_table_get_index`](../include/flashvm/table.h#L30)
and [`fvm_table_set_index`](../include/flashvm/table.h#L24) operate on
the numeric domain of a cell view. Both use the owning context, can wait
for the transport and follow the same range and error contract.

## Run with DisVM

The [AS client](../../lib/styxrpc/tests/flashvm/named_members.as) and
[Limbo peer](../../lib/styxrpc/tests/flashvm/named_members.b) cover a stale
revision, a sparse Array write past the end and a Limbo-created Object.
Use the [paired test command](../../disVM/runtime/STYX-CHANNEL.md#acceptance)
with `--named`. Expect `PASS native named RPC paired VMs`. Add `--tcp`
for loopback TCP or `--jit` for the DisVM JIT.
The [whole hybrid table example](../../lib/styxrpc/tests/flashvm/NAMED_HYBRID_VIEW.md)
shows publication from both VMs, nested writes, typed refs and a graph copy.

[Shared cell protocol](../../lib/styxrpc/reference/named_cell.md) · [Limbo revision API](../../disVM/runtime/styx-named-api/sample.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_object_enumerate` | function | [include/flashvm/property.h:53](../include/flashvm/property.h#L53) |
| `fvm_table_get_index` | function | [include/flashvm/table.h:30](../include/flashvm/table.h#L30) |
| `fvm_table_set_index` | function | [include/flashvm/table.h:24](../include/flashvm/table.h#L24) |
<!-- source-links:end -->

Create a local hybrid Table with [vfs.newTable](STYX_RPC_NEW_TABLE.md). [vfs.packValue](STYX_RPC_PACK_VALUE.md) and [vfs.unpackValue](STYX_RPC_UNPACK_VALUE.md) also use this graph for direct typed byte-array arguments and results.
