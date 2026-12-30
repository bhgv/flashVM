# fvm_styxrpc_pcm_async_status

[Русский](FVM_STYXRPC_PCM_ASYNC_STATUS.ru.md) · [API](STYX_RPC_PCM_ASYNC.md)

## Syntax

```c
#include "flashvm/styxrpc_pcm_async.h"

FVM_Result fvm_styxrpc_pcm_async_status(FVM_StyxPcmAsync *queue,
    FVM_StyxPcmAsyncStatus *out);
```

Library: `flashvm` (OS ports enabled, `FVM_ENABLE_STYXRPC=ON` and compatible SDK).

## Contract

Copy one synchronized lifecycle/transport snapshot without waiting on I/O.

- `queue`: live non-null async queue.
- `out`: non-null caller storage.
- [FVM_OK](../include/flashvm/flashvm.h#L44) fills all fields; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) leaves out unchanged.

State: OPENING (not verified), READY (admission possible), STOPPING (cancel in progress), STOPPED (cancel finished), FAILED (sticky error). pending_frames is accepted sample frames awaiting whole-write confirmation, including the in-flight block; zero when retired. It does not include remote driver buffering and is not played position. finished becomes nonzero after the writer releases the fid and can be joined. Only a short native lock; no allocation or network wait. Snapshot can become stale immediately.

Example: on a later owner turn, `fvm_styxrpc_pcm_async_status(queue, &status)`, check READY before submission, FAILED to report/retire, finished before destroy.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcmAsync` | struct | [src/styxrpc/pcm_async.c:28](../src/styxrpc/pcm_async.c#L28) |
| `FVM_StyxPcmAsyncStatus` | struct | [include/flashvm/styxrpc_pcm_async.h:33](../include/flashvm/styxrpc_pcm_async.h#L33) |
| `fvm_styxrpc_pcm_async_status` | function | [include/flashvm/styxrpc_pcm_async.h:67](../include/flashvm/styxrpc_pcm_async.h#L67) |
<!-- source-links:end -->
