# Nested members of shared Arrays and Objects

[Русский](STYX_RPC_NAMED_PATHS.ru.md) · [Direct members](STYX_RPC_NAMED_MEMBERS.md) · [AS2 View](../../compiler/as2/view/README.md) · [Implementation](../src/styxrpc/session_named_members.cpp)

A named StyxRPC reference points to a shared cell. Reading a plain Array or
Object inside it gives a live view identified by the path of own members from
the cell root. A write traverses that path in the latest version of the graph,
edits the selected node and commits the graph using the cell's revision.

## Syntax

```actionscript
var port = vfs.chan("/jobs");
var q = port.recv(); // Expect ref to an Object with an own Array field named items.
q.items[2] = 99; // Update the element through the shared Object.
q["items"][8] = 77; // Extend the same Array to length nine.
var items = q.items; // Keep the path to the shared Array.
var snapshotSent = port.send(items); // Send the current Array by value.
q = []; // Replace only this variable's binding.
var current = items[2]; // The saved path still reads the shared cell.
var closed = port.delete(); // Retire this channel participant.
```

The peer can create the cell in Limbo with [sharevalue](../../disVM/runtime/styx-named-api/sharevalue.md)
and forward its lease by calling [sendvalue](../../disVM/runtime/styx-named-api/sendvalue.md).
In AS2 View, the receiver and computed keys on the left side are evaluated
left to right, once, before the right side. The assignment then resolves the
saved path in the current revision, including after a confirmed conflict.

## Path, assignment and copy

| Operation | Effect |
| --- | --- |
| `var items = q.items` | Retains the cell and the path through `items`. A replacement Array at this path becomes visible to the retained view. |
| `q.copy = q.items` | Within one cell, stores another edge to the same node. A link to an ancestor can form a cycle. |
| `q.items = peer.items` | Copies the selected subtree when the two views refer to different cells. A later change in the source cell leaves the installed copy intact. |
| `port.send(items)` | Copies the selected subtree. |
| `port.send([q.items, q.copy])` | Samples the cell once in the copied graph. If the two paths reach the same node, the copy preserves that shared identity. |

A view retains its lease until the view becomes unreachable. Own data paths
support up to 32 container keys. An absent final field reads as `undefined`.
If an intermediate key no longer leads to a plain container, further
traversal and mutation report an error. A path travels by value when sent
on its own. Forward the whole reference with `port.send(ref q)`. Nested
paths have no separate reference descriptor on the wire. The member profile
covers ordinary data fields and indices. [Supported types and bounds](STYX_RPC_NAMED_MEMBERS.md)

A path uses the existing named-cell protocol. Each operation can block.
A conditional write uses the complete FVMG frame, limited to 65,536 bytes
including the tag. A reported conflict can be retried on a fresh revision.
A lost acknowledgement can leave the outcome uncertain. Limbo's
[sample](../../disVM/runtime/styx-named-api/sample.md) and
[commit](../../disVM/runtime/styx-named-api/commit.md) edit the same graph.

## Run with DisVM

The [AS companion](../../lib/styxrpc/tests/flashvm/named_nested_members.as)
and [Limbo companion](../../lib/styxrpc/tests/flashvm/named_nested_members.b)
exchange a graph with two paths to one Array. They check a cycle, an
independent copy, edits from both VMs, and the lifetime of a saved path.
Use the [paired test command](../../disVM/runtime/STYX-CHANNEL.md#acceptance)
with `--named`. Add `--tcp` for loopback TCP and `--jit` for DisVM JIT.
Expected marker `PASS native named RPC paired VMs`.
