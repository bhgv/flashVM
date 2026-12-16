# styxrpc_cell_recv_offer

[Русский](cell_recv_offer.ru.md) · [Declaration](../include/styxrpc/named_cell.h#L242) · [Implementation](../src/named_cell_client.inc#L330)

Consume one pending graph offer through the creating fid.

```c
#include <styxrpc/named_cell.h>

StyxRpcIoOutcome styxrpc_cell_recv_offer(StyxRpcVfsFile *file, uint64_t *revision,
    unsigned char **frame, size_t *size);
```

| Argument | Contract |
| --- | --- |
| `file` | Borrowed creator lease of a type 7 cell. |
| `revision` | Output for the revision supplied by the peer. |
| `frame`, `size` | Output for the complete named graph frame and length in bytes, including its tag. Free the returned pointer with `free`. |

On `STYXRPC_IO_OK`, a pending offer is removed from the cell and returned.
When the slot is empty, both numbers are zero and the pointer is NULL.
Failures preserve the outputs. A lost reply can also lose an already
consumed offer. Receiving can wait for the Styx operation to finish.
Serialize operations on this fid and keep the three output locations valid
through return.

The hosted `StyxRpc::launch` SDK exposes `STYXRPC_HAS_CELL_OFFERS`. The
registry checks the creating fid for operation 26. The [C test](../tests/named_authored_cell.inc)
shows creator-only receipt, empty receipt and removal of a draft on
replacement. Use [commit](cell_commit.md) after validating the received graph
and constructing an owner-approved value.

In Limbo, `Cell.recvoffer()` returns the eight revision bytes and a decoded
`ref Styxvalue->Value`, or `(nil, nil)` when empty. A malformed reply or I/O
failure raises. The [paired Limbo module](../tests/flashvm/avm2_cells.b) receives
an AVM2 proposal and publishes the creator's checked frame at that revision.
