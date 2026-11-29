# styxrpc_cell_sample_until

[Русский](cell_sample_until.ru.md) · [Declaration](../include/styxrpc/named_cell.h#L123) · [Implementation](../src/named_channel_client.c#L406)

Read a cell's current revision and complete value as one observation.

## Syntax

```c
#include <styxrpc/named_cell.h>

StyxRpcIoOutcome styxrpc_cell_sample_until(struct StyxClient *session, const void *token,
    uint64_t *revision, unsigned char **frame, size_t *size, StyxRpcNamedStop stop, void *state);
```

## Availability

Available in the hosted `StyxRpc::launch` library. Requires an attached client and a revision-capable `/.channels` service. Verified on Linux64.

## Parameters

| Name | Description |
| --- | --- |
| `session` | Borrowed client connected to the cell's issuing registry. |
| `token` | Borrowed 24-byte token. Keep a live lease or transfer pin through return. |
| `revision` | Writable output for the nonzero revision of this frame. |
| `frame` | Writable output for a newly allocated frame. Release it with `free`. |
| `size` | Writable output for the frame length in bytes, including the tag. |
| `stop` | Optional stop callback invoked on the calling thread. NULL waits normally. |
| `state` | Borrowed callback state through return. NULL is allowed if the callback accepts it. |

## Return value

On `STYXRPC_IO_OK` all three outputs are valid. Their values describe one
point in time even if a writer updates the cell before the reply finishes.
Other outcomes preserve the outputs. `NOT_OPEN` indicates invalid inputs or
refused admission, `FAILED` a definite failure or malformed reply, and
`CANCELLED` a local stop. A failed transfer can report `UNCERTAIN`; a sample
has no write effect. The cell accepts frames up to 65,536 bytes plus an
8-byte revision prefix on this reply.

## Waiting and ownership

The operation uses a private fid. The original lease remains available. A stop callback should return promptly and avoid reentering the same session. A multiplexed transport uses tag cancellation. A sequential transport checks stop between requests. Temporary fid retirement can continue after return.

## Example

```c
uint64_t revision;
unsigned char *snapshot;
size_t length;
if (styxrpc_cell_sample_until(session, token, &revision, &snapshot,
        &length, NULL, NULL) == STYXRPC_IO_OK)
{
    /* Decode snapshot and retain revision for a conditional commit. */
    free(snapshot);
}
```

[Shared cells](named_cell.md) · [styxrpc_cell_commit_until](cell_commit_until.md) · [Paired C check](../tests/named_peer.c)
