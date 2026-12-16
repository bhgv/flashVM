# styxrpc_cell_create_typed_until

[Русский](cell_create_typed_until.ru.md) · [Declaration](../include/styxrpc/named_cell.h#L176) · [Implementation](../src/named_cell_client.inc#L52)

Create a leased scalar cell with a primitive value domain enforced by the
named registry. The type stays fixed for the lifetime of the cell.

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
| `type` | One of the primitive domains below. |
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

Integer domains require normalized zero. The client supplies a value already
in the declared domain. The registry checks the initial frame and every
ordinary or conditional replacement. Rejected frames leave both value and
revision unchanged.

Operation 24 carries the type byte followed by the ordinary tagged initial
value. The reply contains the standard cell token. Attachment, reads, writes,
revision commands and reference descriptors use their existing formats. A
provider that lacks operation 24 rejects typed creation.

`STYXRPC_IO_OK` publishes both outputs after the complete reply. Invalid
arguments return `STYXRPC_IO_NOT_OPEN`. Other failures preserve the outputs.
Cancellation and cleanup follow [ordinary cancellable creation](cell_create_until.md).
Close the returned lease with [styxrpc_vfs_close](vfs_close.md).

The standalone SDK regression checks all five domains, rejected writes and
conditional replacements across mounts. The paired FlashVM/DisVM fixture
checks the AS3 owner conversion and a received UInt32 lease.
[SDK test](../tests/named_peer_typed_cells.inc) · [Paired fixture](../tests/flashvm/fixtures/avm2/README.md)
