# styxrpc_cell_commit

[Русский](cell_commit.ru.md) · [Declaration](../include/styxrpc/named_cell.h#L226) · [Implementation](../src/named_cell_client.inc#L305)

Replace the cell at an expected revision using an existing lease.

```c
#include <styxrpc/named_cell.h>

StyxRpcIoOutcome styxrpc_cell_commit(StyxRpcVfsFile *file, uint64_t revision,
    const void *frame, size_t size, int *applied);
```

| Argument | Contract |
| --- | --- |
| `file` | Borrowed open cell fid. Use the creator fid to publish a new authored graph. |
| `revision` | Nonzero revision from a sample or an accepted offer on the same cell. |
| `frame`, `size` | Borrowed complete replacement frame and length including tag, up to 65,536 bytes. |
| `applied` | Output set to 1 after replacement or 0 after a revision conflict. Written on `STYXRPC_IO_OK`. |

Available in `StyxRpc::launch` with `STYXRPC_HAS_CELL_OFFERS`. The service
uses the existing conditional wire command 9 and its request validation.
The call can wait. Serialize use of the fid and keep arguments valid through
return. Invalid arguments return `STYXRPC_IO_NOT_OPEN`. Unconfirmed
submission or a lost result can return `STYXRPC_IO_UNCERTAIN`.

In the [authored cell check](../tests/named_authored_cell.inc), the creator
submits an approved frame after receiving a proposal. Observe the current
value after an uncertain result. The [token-based form](cell_commit_until.md)
uses a separately attached operation fid for ordinary peer commits.
