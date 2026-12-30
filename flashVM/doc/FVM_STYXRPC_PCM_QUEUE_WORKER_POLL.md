# fvm_styxrpc_pcm_queue_worker_poll

[Русский](FVM_STYXRPC_PCM_QUEUE_WORKER_POLL.ru.md) · [API](STYX_RPC_PCM_QUEUE_WORKER.md)

```c
#include "flashvm/styxrpc_pcm_queue_worker.h"
FVM_Result fvm_styxrpc_pcm_queue_worker_poll(FVM_StyxPcmQueueWorker *worker,
    FVM_StyxPcmQueueWorkerStatus *out);
```

Borrow worker and caller storage. [FVM_OK](../include/flashvm/flashvm.h#L44) copies lifecycle, current/last operation, its result (valid COMPLETE/FAILED), last verified status if info_valid, and finished flag. PENDING can retain old status, not a confirmed effect. INVALID_ARGUMENT leaves out unchanged. No wire I/O.

Library: flashvm with OS ports and FVM_ENABLE_STYXRPC, matching hosted SDK. See the [wire test](../../disVM/native/media/tests/queue_worker.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcmQueueWorker` | struct | [src/styxrpc/pcm_queue_worker.c:18](../src/styxrpc/pcm_queue_worker.c#L18) |
| `FVM_StyxPcmQueueWorkerStatus` | struct | [include/flashvm/styxrpc_pcm_queue_worker.h:36](../include/flashvm/styxrpc_pcm_queue_worker.h#L36) |
| `fvm_styxrpc_pcm_queue_worker_poll` | function | [include/flashvm/styxrpc_pcm_queue_worker.h:68](../include/flashvm/styxrpc_pcm_queue_worker.h#L68) |
<!-- source-links:end -->
