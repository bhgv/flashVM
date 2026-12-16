# styxrpc_cell_offer

[Русский](cell_offer.ru.md) · [Declaration](../include/styxrpc/named_cell.h#L234) · [Implementation](../src/named_cell_client.inc#L317)

Offer a complete detached graph to the creator of an authored cell.

```c
#include <styxrpc/named_cell.h>

StyxRpcIoOutcome styxrpc_cell_offer(StyxRpcVfsFile *file, uint64_t revision,
    const void *frame, size_t size, int *queued);
```

| Argument | Contract |
| --- | --- |
| `file` | Borrowed open root lease attached to a type 7 cell after creation. |
| `revision` | Nonzero revision from a [sample](cell_sample_until.md) of this cell. |
| `frame`, `size` | Borrowed complete FVMG with the ordinary named-value tag. The size includes that tag and can reach 65,536 bytes. |
| `queued` | Output written on `STYXRPC_IO_OK`. 1 means queued. 0 indicates a conflict, an occupied slot or an unavailable creator. |

Available in `StyxRpc::launch` with `STYXRPC_HAS_CELL_OFFERS`. The registry
must implement operation 25. The call can wait for Styx and borrows all
arguments until return. Serialize calls using the same fid. Invalid input
returns `STYXRPC_IO_NOT_OPEN`. An unconfirmed submission can return
`STYXRPC_IO_UNCERTAIN`.

Queueing leaves the current value and revision intact. The creator can
[receive the offer](cell_recv_offer.md) and check it before replacing the
value. The [paired C test](../tests/named_authored_cell.inc) queues a modified
graph, verifies the visible snapshot and checks conflicting offers.

In Limbo, `Cell.offer(revision, val)` takes the eight revision bytes from
`Cell.sample` and a `ref Styxvalue->Value.Graph`. The two inputs stay with
the caller. The method returns the same 1 or 0 reply and raises on invalid
input, malformed reply or I/O failure. The [paired Limbo module](../tests/flashvm/avm2_cells.b)
offers a new graph in the FlashVM creator's cell.
