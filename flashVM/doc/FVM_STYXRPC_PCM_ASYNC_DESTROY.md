# fvm_styxrpc_pcm_async_destroy

[Русский](FVM_STYXRPC_PCM_ASYNC_DESTROY.ru.md) · [API](STYX_RPC_PCM_ASYNC.md)

## Syntax

```c
#include "flashvm/styxrpc_pcm_async.h"

void fvm_styxrpc_pcm_async_destroy(FVM_StyxPcmAsync *queue);
```

Library: `flashvm` (OS ports enabled, `FVM_ENABLE_STYXRPC=ON` and compatible SDK).

## Contract

Cancel, join and consume the owned writer. NULL is accepted. No return value.

- `queue`: owned queue, no concurrent callers or callbacks may remain. The borrowed session must still be valid until this call returns.

Cancels any pending wire operation, drops queued blocks, joins and releases copied paths, queue memory and synchronization. May wait; do not call from ActionScript or a synchronous owner while the worker is active. Call after observing finished or after shutting down the session. A disconnected peer's physical side effects cannot be acknowledged; no retry or fallback. Do not use any former output table or queue after return.

Example: stop the table, unregister callbacks, poll finished outside script and call `fvm_styxrpc_pcm_async_destroy(queue)`; then release the session.
