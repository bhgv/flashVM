# Shared value cells on a named channel

[Русский](named_cell.ru.md) · [Header](../include/styxrpc/named_cell.h) · [Channels](named_channel.md) · [FlashVM](https://github.com/bhgv/flashVM/blob/master/flashVM/doc/STYX_RPC_NAMED_SEND.md)

A cell belongs to one attached registry. The issuer uses host entropy and a
serial to identify it. Each open cell fid holds a lease. A named channel also
holds the lease while the descriptor is pending, while it is queued in a
buffered port and after moving to the reading fid, up to its next
request or clunk. The receiver opens its own lease before
starting another channel operation. Final release retires the token.

A cell accepts portable number, counted text, Boolean, null and undefined
frames, plus the FlashVM graph snapshot used by ordinary named messages.
A write replaces the complete frame atomically. Successive reads and writes
are separate operations. Serialize operations on each fid. The value may
change type on any assignment in an unrestricted cell. Graph reads return a
snapshot. A typed cell fixes its admission policy at creation. Its creator
fid can publish an authored marker or a complete class graph, depending on
the domain.

Use the [C and Limbo tutorial](../examples/shared-cell/README.md) to follow a live
reference across two mounts, from creation through its last close. Calls using
an existing fid suit a serialized owner. The token-based read and write forms
use a separate operation fid for cancellation.

| C client call | Contract |
| --- | --- |
| [`styxrpc_cell_create`](cell_create.md) | Create a cell and receive its first lease and token. |
| [`styxrpc_cell_attach`](cell_attach.md) | Open a lease from a received token. |
| [`styxrpc_cell_get`](cell_get.md) | Read a complete value frame. |
| [`styxrpc_cell_set`](cell_set.md) | Replace the complete value frame. |

| C call with cancellation | Contract |
| --- | --- |
| [Create with stop](cell_create_until.md) | Transfer the token and first lease only after a complete successful reply. |
| [Create a typed cell with stop](cell_create_typed_until.md) | Check primitive values or restrict authored marker publication to the creator fid. |
| [Attach with stop](cell_attach_until.md) | Attach a fresh fid to a borrowed live token. |
| [Read with stop](cell_read_until.md) | Fetch the value on a separate temporary fid, leaving the original lease available. |
| [Write with stop](cell_write_until.md) | Replace the frame once and preserve uncertainty if an in-flight value write loses acknowledgement. |

Keep an existing lease or the received descriptor's transfer pin alive
while attaching, reading or writing by token. A stopped operation can
retire its temporary fid after returning. The server applies only
complete replacement frames. Closing a writer does not roll back a
replacement already accepted.

Close leases with [`styxrpc_vfs_close`](vfs_close.md). Providers enable shared cells
with [`styxrpc_named_cells_enable`](named_cells_enable.md) before opening endpoints.
The [value frame validator](cell_value.md) checks the envelope and checksum of graph
frames. The receiving VM validates and decodes the graph body.

The wire extends [`/.channels`](named_channel.md) with operations 4 through 9
and 24. [Typed creation](cell_create_typed_until.md) uses operation 24.
Create takes a value frame and replies with a 24-byte token. Attach takes
that token and acknowledges at completion of the request. Get takes an empty
body and replies with the current value frame. Set takes a value frame and
acknowledges the replacement. Each cell uses a separate read/write Styx fid.

Every descriptor starts with tag 8 and the 24-byte token.

| Form | Bytes after the token |
| --- | --- |
| Root | Empty. |
| Path with decimal coercion | Count (UInt8, 1–32), then each key as a UInt16BE length and that many bytes. |
| Typed path | Zero marker, count (UInt8, 1–32), then the typed records below. |

| Kind (UInt8) | Payload | Meaning |
| --- | --- | --- |
| 0 | UInt32BE in 0–4,294,967,294 | Numeric slot. |
| 1 | UInt16BE length and counted name | String key in a hybrid table. For plain Array and Object, canonical decimal names address numeric storage. |
| 2 | UInt16BE length and counted name | Canonical decimal coercion, including in hybrid tables. |

The total descriptor limit is 65,536 bytes. Counted names may be empty.
Encoders use the short form for paths consisting entirely of kind 2.
The common C validator runs in both the native DisVM service and the
standalone libstyxrpc service. Both keep the root alive through rendezvous
and until the recipient's next operation or clunk. Clients resolve keys
against the current graph. Attachment takes the original token. A path
descriptor carries root authority.

[Read typed descriptors](named_cell_path_read.md) · [Write typed descriptors](named_cell_path_write.md)
· [Read coerced paths](named_cell_ref_read.md) · [Write coerced paths](named_cell_ref_write.md)

Use [sample](cell_sample_until.md) and [conditional commit](cell_commit_until.md)
to edit a sampled frame without overwriting a newer revision. Every accepted
replacement, including an ordinary set, advances the revision. A conflict
leaves the current value unchanged. Both commands use the same leased service.

| `/.channels` command | Request body on a cell fid | Reply body after the UInt32BE byte count |
| --- | --- | --- |
| 8 | Empty | Nonzero UInt64BE revision followed by a full value frame. |
| 9 | Expected UInt64BE revision followed by a full replacement frame. | One byte. 1 means applied and 0 means conflict. |
| 25 | Expected UInt64BE revision followed by an ordinary graph frame. | One byte. 1 means queued and 0 means stale, occupied or creator unavailable. |
| 26 | Empty. | The queued revision and graph, or a one-byte null frame when empty. |

The frame includes its tag and can contain up to 65,536 bytes. The revision
adds eight bytes where specified. Revisions start at 1. UInt64 exhaustion
rejects further writes. Invalid or incomplete commands leave the cell
unchanged. A commit reply must be drained before reusing its fid. Native
DisVM and standalone libstyxrpc check and replace under the same service
operation lock.

An attached root can [offer a graph](cell_offer.md) to a type 7 cell.
The [owner's receive](cell_recv_offer.md) consumes that offer. A replacement
or creator close also empties the slot. The owner checks the graph in
its own VM and can [commit](cell_commit.md) the validated value through the
creator fid using the offered revision. The frame limit applies to the
named value. Styx fragments the exchange according to the negotiated
message size and fid I/O unit.

In [Limbo](https://github.com/bhgv/flashVM/blob/master/disVM/module/styxnamed.m), `share(frame)` allocates a cell and
`adopt(frame)` attaches to a received descriptor. Use `cell.get()` and
`cell.set(value)` for the shared value frame. `cell.payload()` returns the descriptor
for forwarding and `cell.close()` releases the lease. The tagged frames can
carry scalars or graph snapshots while the Limbo handle has type `ref Cell`.
[Paired AS example](../tests/flashvm/named_typed_paths.as) · [Paired Limbo example](../tests/flashvm/named_typed_paths.b).
[Styx integration test for the standalone SDK](../tests/named_peer.c)

[Portable Table access attributes](table_access.md)
