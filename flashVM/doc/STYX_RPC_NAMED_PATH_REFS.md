# Passing a reference to a nested member

[Русский](STYX_RPC_NAMED_PATH_REFS.ru.md) · [Live paths](STYX_RPC_NAMED_PATHS.md) · [Protocol](../../lib/styxrpc/reference/named_cell.md)

The operand `ref q.items[2]` captures a path to a member of an already
shared cell. It retains the cell lease and the evaluated keys `items`
and `2`. A named channel carries the reference between FlashVM and Limbo.
Each operation follows the path from the current root. If another writer
replaces `items` with a plain Array, the reference selects item 2 of that Array.

## Syntax and example

The sender first binds `q` to a shared cell. The index `i` is evaluated once
when the reference is captured. Sending waits for a channel peer.

```actionscript
var port = vfs.chan("/jobs");
var q = port.recv(); // Attach the shared cell with an items field.
var i = 2; // Choose the terminal index.
var sent = port.send(ref q.items[i]); // Transfer the exact live path.
var closed = port.delete(); // Retire the sender's participant.
```

Store the received binding in an unused own field to write through it.
Forwarding with `ref` preserves the issuing cell and the captured keys.

```actionscript
var port = vfs.chan("/jobs");
var bindings = []; // Keep the incoming binding in a fresh own field.
bindings.value = port.recv(); // Attach the path as a writable binding.
var previous = bindings.value; // Read the current value at that path.
bindings.value = 99; // Update the selected member in the shared cell.
var forwarded = port.send(ref bindings.value); // Another participant attaches the same path.
var closed = port.delete(); // Retire this channel participant.
```

In `var x = port.recv(); x = 99;`, assignment replaces the local binding
of `x`. An ordinary `port.send(bindings.value)` copies the value read.
In a mixed Array such as `[17, ref q.items[i]]`, the number travels by
value and the second entry retains the live reference.

## Limits and errors

Each path contains 1 through 32 keys, including its terminal key.
Intermediate keys must select ordinary Array, Object or hybrid table data. An absent
final member reads as `undefined`. Writing a supported index can grow the
Array. The write checks the revision of the owning cell. Invalid path
shape, a stale token or a broken session reports an error. A lost
acknowledgement can leave the write uncertain. An attached path holds its
own lease after the channel closes. Tokens are scoped to their issuing
session. A path descriptor carries the authority of the root cell.

## Exchange with Limbo

The [indexed Limbo view](../../disVM/runtime/STYX-NAMED-TABLE.md) supports `cell.items[2]`.

Limbo can send `ref cell.items[2]` and `ref cell.items["2"]` as independent
aliases to two entries of the same hybrid table. FlashVM reads and writes
each alias in its original key domain. Recapturing a binding with `ref`
forwards its token and complete typed path. Snapshotting an outer Array
copies the aliases' current values from the same root sample. When AS
binds a whole hybrid table, it can also capture `ref q[2]` and `ref q["2"]`.
They use the same typed descriptors as their Limbo equivalents.
[Whole table example](../../lib/styxrpc/tests/flashvm/NAMED_HYBRID_VIEW.md)

[Table.capture](../../disVM/runtime/styx-named-api/table_capture.md) ·
[Paired AS example](../../lib/styxrpc/tests/flashvm/named_typed_paths.as) ·
[Paired Limbo example](../../lib/styxrpc/tests/flashvm/named_typed_paths.b)

[Cell.at](../../disVM/runtime/styx-named-api/at.md) opens an independent
lease for a path relative to another cell. Use `getvalue()`, `setvalue()`,
`payload()` and `close()`.
The [AS example](../../lib/styxrpc/tests/flashvm/named_path_refs.as) and
[Limbo example](../../lib/styxrpc/tests/flashvm/named_path_refs.b) change a
String, write through a forwarded binding and replace the selected value
with an Array from Limbo. AS then writes inside that Array.
Run the [paired test](../../disVM/runtime/STYX-CHANNEL.md#acceptance) with
`--named`. Add `--tcp` or `--jit` as needed. Expect
`PASS native named RPC paired VMs`.
