# styxrpc_cell_commit_until

[Русский](cell_commit_until.ru.md) · [Declaration](../include/styxrpc/named_cell.h#L113) · [Implementation](../src/named_channel_client.c#L453)

Replace a shared cell's value only if its revision still matches the sample.

## Syntax

```c
#include <styxrpc/named_cell.h>

StyxRpcIoOutcome styxrpc_cell_commit_until(struct StyxClient *session, const void *token,
    uint64_t revision, const void *frame, size_t size, int *applied, StyxRpcNamedStop stop, void *state);
```

## Availability

Available in the hosted `StyxRpc::launch` library. Requires an attached client and a revision-capable `/.channels` service. Verified on Linux64.

## Parameters

| Name | Description |
| --- | --- |
| `session` | Borrowed client connected to the cell's issuing registry. |
| `token` | Borrowed 24-byte token. Keep a live lease or transfer pin through return. |
| `revision` | Nonzero revision obtained by sampling this cell. |
| `frame` | Borrowed complete scalar or graph frame, readable until return. |
| `size` | Frame length including the tag, at most 65,536 bytes. |
| `applied` | Writable output. 1 means applied and 0 means conflict. |
| `stop` | Optional stop callback invoked on the calling thread. NULL waits normally. |
| `state` | Borrowed callback state through return. NULL is allowed if the callback accepts it. |

## Return value

On `STYXRPC_IO_OK`, `applied` is 1 on replacement and 0 when a newer
revision won. A conflict leaves the cell unchanged. Take a new sample
before deriving another candidate. Every complete replacement, including
ordinary [set](cell_set.md), advances the revision.

Other outcomes preserve `applied`. `NOT_OPEN` means invalid input or refused
admission. `FAILED` indicates a definite I/O failure. `CANCELLED` indicates
local stop before a possibly effective value fragment. An unconfirmed
write or an unreadable result after submission reports `UNCERTAIN`.
The write may already be visible. Reconcile using the current value
before deciding whether to retry.

## Waiting and ownership

The operation uses a private fid. The original lease remains available. A stop callback should return promptly and avoid reentering the same session. A multiplexed transport uses tag cancellation. A sequential transport checks stop between requests. Temporary fid retirement can continue after return.

## Example

```c
const unsigned char enabled[] = {STYXRPC_NAMED_BOOLEAN, 1};
int applied;
StyxRpcIoOutcome outcome = styxrpc_cell_commit_until(session, token,
    revision, enabled, sizeof(enabled), &applied, NULL, NULL);
if (outcome == STYXRPC_IO_OK && !applied)
{
    /* A peer wrote first. Sample again before building another candidate. */
}
```

[Shared cells](named_cell.md) · [styxrpc_cell_sample_until](cell_sample_until.md) · [Paired C check](../tests/named_peer.c)
