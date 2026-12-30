# fvm_styxrpc_pcm_queue_worker_take

[English](FVM_STYXRPC_PCM_QUEUE_WORKER_TAKE.md) · [API](STYX_RPC_PCM_QUEUE_WORKER.ru.md)

```c
#include "flashvm/styxrpc_pcm_queue_worker.h"
FVM_Result fvm_styxrpc_pcm_queue_worker_take(FVM_StyxPcmQueueWorker *worker,
    FVM_StyxPcmQueueWorkerStatus *out);
```

Заимствовать worker/out. [FVM_OK](../include/flashvm/flashvm.h#L44) получает один COMPLETE и освобождает mailbox в IDLE; отдельно проверить out.result ([FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) при чистом отказе полной FIFO). NOT_FOUND пока не завершено либо остановлено; ERROR при терминальном отказе; INVALID_ARGUMENT при NULL. При ошибке out сохраняется; опрашивать отказ отдельно. Без сетевого I/O.

Библиотека: flashvm с OS ports и FVM_ENABLE_STYXRPC, соответствующий hosted SDK. См. [wire-тест](../../disVM/native/media/tests/queue_worker.c).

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
