# fvm_styxrpc_pcm_queue_worker_take

[Русский](FVM_STYXRPC_PCM_QUEUE_WORKER_TAKE.ru.md) · [API](STYX_RPC_PCM_QUEUE_WORKER.md)

```c
#include "flashvm/styxrpc_pcm_queue_worker.h"
FVM_Result fvm_styxrpc_pcm_queue_worker_take(FVM_StyxPcmQueueWorker *worker,
    FVM_StyxPcmQueueWorkerStatus *out);
```

Borrow worker/output. [FVM_OK](../include/flashvm/flashvm.h#L44) consumes one COMPLETE snapshot and frees mailbox to IDLE; inspect out.result separately ([FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for clean full FIFO). NOT_FOUND when not complete or stopped; ERROR on sticky failure; INVALID_ARGUMENT on NULL. On error preserve out; poll failure separately. No wire I/O.

Library: flashvm with OS ports and FVM_ENABLE_STYXRPC, matching hosted SDK. See the [wire test](../../disVM/native/media/tests/queue_worker.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcmQueueWorker` | struct | [src/styxrpc/pcm_queue_worker.c:18](../src/styxrpc/pcm_queue_worker.c#L18) |
| `FVM_StyxPcmQueueWorkerStatus` | struct | [include/flashvm/styxrpc_pcm_queue_worker.h:36](../include/flashvm/styxrpc_pcm_queue_worker.h#L36) |
| `fvm_styxrpc_pcm_queue_worker_take` | function | [include/flashvm/styxrpc_pcm_queue_worker.h:77](../include/flashvm/styxrpc_pcm_queue_worker.h#L77) |
<!-- source-links:end -->
