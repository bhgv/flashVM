# fvm_styxrpc_pcm_async_start

[Русский](FVM_STYXRPC_PCM_ASYNC_START.ru.md) · [API](STYX_RPC_PCM_ASYNC.md)

## Syntax

```c
#include "flashvm/styxrpc_pcm_async.h"

FVM_Result fvm_styxrpc_pcm_async_start(struct StyxClient *session,
    const char *data, const char *control, unsigned rate, unsigned channels,
    FVM_StyxPcmAsync **out);
```

Library: `flashvm` (OS ports enabled, `FVM_ENABLE_STYXRPC=ON` and compatible SDK).

## Contract

Start an asynchronous writer for the explicitly selected DisVM/VFS grant.

- `session`: non-null attached, borrowed until destroy.
- `data`, `control`: distinct, nonempty relative paths on that session. Copied before return; no default path or native fallback.
- `rate`: exact source/output rate in Hz (8000–192000).
- `channels`: 1 or 2.
- `out`: required, receives the owned queue on success and NULL otherwise.

FVM_OK means that a thread started, not that remote open succeeded. The initial state is OPENING; the worker checks the actual format and opens playback only. FVM_INVALID_ARGUMENT rejects missing/invalid arguments; FVM_OUT_OF_MEMORY denotes allocation failure; FVM_ERROR denotes synchronization/thread initialization failure. No caller network I/O; may allocate and create a native thread. Failed remote open appears asynchronously as FAILED in status. Destroy after unregistering callbacks and before freeing the session.

Example: `fvm_styxrpc_pcm_async_start(session, data, ctl, 48000, 2, &queue)` for that exact mount geometry.
