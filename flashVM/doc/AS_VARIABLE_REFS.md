# ActionScript variable references

[Русский](AS_VARIABLE_REFS.ru.md) · [AS2 compiler](../../compiler/as2/view/README.md) · [Executable check](../tests/styxrpc/peer-ref.as)

A [named-channel ref can carry a nested path](STYX_RPC_NAMED_PATH_REFS.md) within a shared cell.

In the AS2 view profile, `ref counter` captures an existing root movie
variable. `ref model.count` captures the evaluated owner and its own property
name. `ref rows[index]` also captures the evaluated owner and a computed key.
The key is evaluated once at capture. The same captured slot is used if the
variable holding the index later changes. Expressions such as `ref (counter + 1)`
have no storage and are rejected.

```actionscript
var source = [1, 2, 3];
var ch = channel.create("ref", 1);
var accepted = ch.send(ref source);
var view = ch.recv();
view[2] = 99;
view = [4, 5, 6];
var observed = source[2]; // 99
var closed = ch.close();
```

`ref [1, 2, 3]`, `ref 2` and `ref "text"` evaluate the literal once and store it
in a private cell. The reference keeps that cell alive. Within one context
`view[2] = 99` reaches the original Array. An ordinary Array can grow when
a write targets a new index under the usual ActionScript rules.

Assigning a whole value to `view` replaces its local binding. Assigning a
new reference to the same name points it at the new cell. `ref view`
recaptures the current binding. To assign to the received cell itself,
receive the reference into an own object field and assign through that
field. [Field write example](STYX_RPC_NAMED_RECV.md)

Within one context, `[17, ref counter]` stores an ordinary value followed
by a live slot for `counter`. Reading or assigning the second element
accesses the source slot. A dense Array sent on a
[named channel](STYX_RPC_NAMED_VECTOR.md) preserves its explicit direct
reference slots. Use `send(ref rows[index])` to pass a single live slot.

`channel.create("ref", capacity)` creates a same-context FIFO of 1 through
65536 elements. `send` accepts a scalar or reference and returns false when
the FIFO is full. `recv()` returns the oldest message or undefined while the
queue is empty. `close()` discards the queue. The FIFO and the aliases keep
their source owners reachable through GC. Its default mode and `channel.NOWAIT` both probe readiness.

The reference FIFO stays within one context. Live Int32 references from
another process use [wire descriptors](../../lib/styxrpc/reference/int_variable_refs.md).
A read followed by a write uses two operations.

[VFS named channels](STYX_RPC_NAMED_SEND.md) also publish fresh writable
slots on the StyxRPC session. A slot may hold a scalar or a serializable
graph. Plain Arrays and Objects support [live member paths](STYX_RPC_NAMED_PATHS.md).
Other graphs read as snapshots. Assignment through a bound field replaces the whole cell.
Existing Array elements and Object properties are supported. In an Array,
`1` and `"1"` identify the same element. In a native table, these are
two independent slots. Capture an existing own numeric entry with
`ref table[index]`. The supported AS numeric indices are integers from
0 through 4,294,967,295. The C table API preserves its existing integer key type.

`table[aliasIndex] = port.recv()` can bind a reference at an unused numeric
index of a native table. Reads, writes and subsequent reference capture
use the same cell. Removing a numeric entry with `delete table[index]` drops
that binding. A peer with its own live cell lease can still access the cell.

An ordinary `port.send(table)` reads supported live slots into a detached
graph. The receiver sees their values as ordinary stored entries. The
[named-channel snapshot rules](STYX_RPC_NAMED_SEND.md) apply to nested tables,
arrays, and objects as well. Use `ref` to forward a live slot itself.

[Paired AS](../../lib/styxrpc/tests/flashvm/named_exchange.as) ·
[Rebinding test](../../lib/styxrpc/tests/flashvm/named_ref_bindings.as) · [Paired Limbo](../../lib/styxrpc/tests/flashvm/named_pair.b) ·
[C table API](../include/flashvm/table.h).
