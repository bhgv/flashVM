# styxrpc_server_io_retiring

[Русский](server_io_retiring.ru.md) · [Deferred I/O](../DEFERRED_IO.md)

## Syntax

```c
#include <styxrpc/serve.h>

int styxrpc_server_io_retiring(void);
```

Hosted C99, target `StyxRpc::serve`.

## Contract

No arguments. In an ordinary owner-side callback on a hosted server,
returns 1 when a clunked fid still has deferred byte I/O retained by that
server, otherwise 0. Outside the dispatcher or in a deferred I/O
worker, returns 0. It examines the owner-only pending list; it neither
waits nor starts work and allocates no memory. No cookie, callback or
session ownership is transferred.

This is not a count of open files, an authorization check, the status of
another session or a proof that a physical device has stopped. A
successful Rclunk can precede the provider's actual close callback.
A provider can publish this observation from an ordinary read-only
control callback while its server remains responsive. A caller that
needs exclusive re-admission must still attempt the authorized open
exactly once after the observation; a concurrent open can still win.

## Example

The [PCM tree](../../../disVM/native/media/pcm_tree.c) uses this query
at the reserved ordinary `audioctl` offset 128, in a one-byte read.
The [capture restart test](../../../disVM/native/media/tests/capture.c)
delays backend retirement after Tflush and exercises real StyxRPC
re-admission, cancellation during Topen, and a bounded retirement timeout.
[Provider contract](../../../disVM/native/media/README.md#file-contract).

[Header](../include/styxrpc/serve.h) · [Implementation](../src/serve_deferred_io.inc) ·
[styxrpc_server_io_cancelled](server_io_cancelled.md)
