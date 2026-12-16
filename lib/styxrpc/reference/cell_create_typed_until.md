# styxrpc_cell_create_typed_until

[Русский](cell_create_typed_until.ru.md) · [Declaration](../include/styxrpc/named_cell.h#L176) · [Implementation](../src/named_cell_client.inc#L52)

Create a leased cell with an immutable value admission policy in the named registry.

```c
#include <styxrpc/named_cell.h>

StyxRpcIoOutcome styxrpc_cell_create_typed_until(struct StyxClient *session,
    unsigned type, const void *frame, size_t size, void *token,
    StyxRpcVfsFile **out, StyxRpcNamedStop stop, void *state);
```

The hosted SDK exports the function through `StyxRpc::launch`. The header
feature macro `STYXRPC_HAS_TYPED_CELLS` identifies this version. The
attached provider must support typed creation at `/.channels`.

| Parameter | Meaning |
| --- | --- |
| `session` | Borrowed attached client, valid through return. |
| `type` | One of the domains below. |
| `frame`, `size` | Borrowed initial value, including its tag, in 1–65,536 bytes. |
| `token` | Writable 24-byte buffer for the returned identity. |
| `out` | Writable pointer slot for the first owned read/write lease. |
| `stop`, `state` | Optional stop callback and borrowed context. The caller thread runs the callback during the operation. |

| Domain | Byte | Accepted value frame |
| --- | --- | --- |
| `STYXRPC_CELL_BOOLEAN` | 1 | Boolean. |
| `STYXRPC_CELL_NUMBER` | 2 | Binary64 number. |
| `STYXRPC_CELL_INT32` | 3 | Binary64 integer from −2,147,483,648 through 2,147,483,647. |
| `STYXRPC_CELL_UINT32` | 4 | Binary64 integer from 0 through 4,294,967,295. |
| `STYXRPC_CELL_STRING` | 5 | Counted text or null. |
| `STYXRPC_CELL_AUTHORED` | 6 | Null or a Text tag and exactly 16 lowercase hexadecimal digits, with a nonzero numeric value. |
| `STYXRPC_CELL_AUTHORED_GRAPH` | 7 | Null or a complete authored graph frame. |

Integer domains require normalized zero. The client supplies a value already
in the declared domain. The registry checks the initial frame and every
ordinary or conditional replacement. Rejected frames leave both value and
revision unchanged.

For `STYXRPC_CELL_AUTHORED`, a non-null marker can be published only through
the creator fid returned in `out`. A separately attached fid can read the
marker and can write null using SET or COMMIT. Forwarding a token transfers a
lease with those same rights. A rejected request leaves the value and revision
unchanged. Close its failed operation fid and attach a fresh one. Closing the
creator ends marker publication. Remaining leases can still read and clear.
The host VM owns the meaning of each marker and checks its authored value
before publication. The C SDK feature macro is `STYXRPC_HAS_AUTHORED_CELLS`.
[Admission code](../src/named_cell_store.c) · [Wire format](../src/named_cell_wire.c)

For type 7, a non-null frame contains tag 12, a nonzero big-endian
UInt64 serial and the entire FVMG snapshot. The creator fid publishes
strictly increasing serials. The registry retains the latest two published
snapshots. An attached fid can read the current bytes and write null or
reinstall either complete approved frame with SET or COMMIT. Clearing
preserves the history. Publishing a third graph evicts the first.
Existing leases can still select retained frames after the creator closes.
The frame is bounded to 65,536 bytes including the prefix. The SDK macro
is `STYXRPC_HAS_AUTHORED_GRAPH_CELLS`. See
[styxrpc_cell_graph](cell_graph.md) for parsing.

In Limbo, `Styxnamed.sharegraph` opens such a cell and returns its
creator lease. `Cell.getval` decodes the data, while `Cell.get` preserves
the serial and the complete frame for replay.

A peer can submit an edited detached graph through [operation 25](cell_offer.md).
The creator retrieves it through [operation 26](cell_recv_offer.md) and
approves its own typed value with a [conditional commit](cell_commit.md).

Operation 24 carries the type byte followed by the ordinary tagged initial
value. The reply contains the standard cell token. Attachment, reads, writes,
revision commands and reference descriptors use their existing formats. A
provider that lacks operation 24 rejects typed creation.

`STYXRPC_IO_OK` publishes both outputs after the complete reply. Invalid
arguments return `STYXRPC_IO_NOT_OPEN`. Other failures preserve the outputs.
Cancellation and cleanup follow [ordinary cancellable creation](cell_create_until.md).
Close the returned lease with [styxrpc_vfs_close](vfs_close.md).

The standalone SDK checks primitive domains across mounts. The authored case
also runs with a real DisVM registry as provider. The paired FlashVM/DisVM
fixture checks UInt32 conversion and passes an authored lease through Limbo
and back into a checked AVM2 slot.
[Primitive test](../tests/named_peer_typed_cells.inc) ·
[Authored test](../tests/named_authored_cell.inc) ·
[Paired fixture](../tests/flashvm/fixtures/avm2/README.md)
