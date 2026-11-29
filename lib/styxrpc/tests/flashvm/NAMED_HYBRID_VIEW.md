# Share a whole hybrid table between ActionScript and Limbo

[Русский](NAMED_HYBRID_VIEW.ru.md) · [AS member access](../../../../flashVM/doc/STYX_RPC_NAMED_MEMBERS.md) · [Limbo table views](../../../../disVM/runtime/STYX-NAMED-TABLE.md)

Use a whole-table reference when both applications need to select and
edit entries after the table is published. This example runs in the
ordinary named StyxRPC pair. Limbo publishes a hybrid table containing a
nested hybrid node and a cycle. ActionScript publishes its own native
table in the reverse direction.

## Follow the exchange

| Phase | Limbo | ActionScript |
| --- | --- | --- |
| Open | Creates a cell from a [Styxvalue.DataGraph](../../../../disVM/module/styxvalue.m#L51) and sends its descriptor. | Binds the result of `port.recv()`. Saves the path to the nested hybrid node. |
| Edit | Uses `Cell.view()` to observe the shared entries. | Writes numeric key `2` and string key `"2"` at the root and in the nested node. Tests both key domains at the largest portable index. |
| Capture | Compares all four descriptors with the equivalent Limbo `ref` paths. | Stores two aliases in a local Array and hands their paths to the peer. The computed index is evaluated once. |
| Copy | Changes the root and replaces the nested node, then sends back the earlier snapshot. | Reads current data from the saved path, writes after rebinding the original root variable and reads the earlier values from the snapshot. Traverses the cycle in the copy. |
| Publish back | Attaches the AS-published table and updates both key types. Closes its own leases. | Reads the Limbo updates through the publishing variable and writes through the same binding. |

The [ActionScript companion](named_hybrid_view.as) borrows the named port.
The [Limbo companion](named_hybrid_view.b) owns its Cell and Table leases.
The surrounding pair closes the channel participant. A saved AS view holds
its cell lease while it is reachable. The two programs exchange one graph
format and the [same typed path descriptors](../../reference/named_cell.md).

## Build and run

Use a workspace build with DisVM, hosted Limbo, the FlashVM StyxRPC player,
AS2 View, FIR and SWL. Run the [paired command](../../../../disVM/runtime/STYX-CHANNEL.md#acceptance)
with `--named`. It compiles both companions, mounts the peer and runs the
exchange. Add `--tcp` for loopback TCP or `--jit` for both VMs' JIT paths.

The successful run prints `PASS native named RPC paired VMs`.
A key mismatch, incorrect write, changed descriptor or lost copy identity
fails the test. The live profile covers own data and revision-checked
writes. [Supported operations and limits](../../../../flashVM/doc/STYX_RPC_NAMED_MEMBERS.md#supported-operations)

[AS send](../../../../flashVM/doc/STYX_RPC_NAMED_SEND.md) ·
[AS recv](../../../../flashVM/doc/STYX_RPC_NAMED_RECV.md) ·
[Limbo sharevalue](../../../../disVM/runtime/styx-named-api/sharevalue.md) ·
[Limbo Table.capture](../../../../disVM/runtime/styx-named-api/table_capture.md)
