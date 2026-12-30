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

[FVM_OK](../include/flashvm/flashvm.h#L44) means that a thread started, not that remote open succeeded. The initial state is OPENING; the worker checks the actual format and opens playback only. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects missing/invalid arguments; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) denotes allocation failure; [FVM_ERROR](../include/flashvm/flashvm.h#L45) denotes synchronization/thread initialization failure. No caller network I/O; may allocate and create a native thread. Failed remote open appears asynchronously as FAILED in status. Destroy after unregistering callbacks and before freeing the session.

Example: `fvm_styxrpc_pcm_async_start(session, data, ctl, 48000, 2, &queue)` for that exact mount geometry.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcmAsync` | struct | [src/styxrpc/pcm_async.c:28](../src/styxrpc/pcm_async.c#L28) |
| `fvm_styxrpc_pcm_async_start` | function | [include/flashvm/styxrpc_pcm_async.h:47](../include/flashvm/styxrpc_pcm_async.h#L47) |
<!-- source-links:end -->
