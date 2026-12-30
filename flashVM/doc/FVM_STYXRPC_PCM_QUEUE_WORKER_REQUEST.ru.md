# fvm_styxrpc_pcm_queue_worker_request

[English](FVM_STYXRPC_PCM_QUEUE_WORKER_REQUEST.md) · [API](STYX_RPC_PCM_QUEUE_WORKER.ru.md)

```c
#include "flashvm/styxrpc_pcm_queue_worker.h"
FVM_Result fvm_styxrpc_pcm_queue_worker_request(FVM_StyxPcmQueueWorker *worker,
    FVM_StyxPcmQueueOp operation, const short *samples, size_t frames);
```

Заимствовать живой worker. STATUS, PAUSE, RESUME, CLEAR требуют samples=NULL/frames=0; SEND копирует frames×channels native signed 16-bit значений, до 4096 байт. OK означает приём mailbox; NOT_FOUND — открытие/занято/остановлено; ERROR — отказ; INVALID_ARGUMENT — неверный ввод. Без ожидания сети. До take новая команда не принимается.

Библиотека: flashvm с OS ports и FVM_ENABLE_STYXRPC, соответствующий hosted SDK. См. [wire-тест](../../disVM/native/media/tests/queue_worker.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcmQueueOp` | enum | [include/flashvm/styxrpc_pcm_queue_worker.h:26](../include/flashvm/styxrpc_pcm_queue_worker.h#L26) |
| `FVM_StyxPcmQueueWorker` | struct | [src/styxrpc/pcm_queue_worker.c:18](../src/styxrpc/pcm_queue_worker.c#L18) |
| `fvm_styxrpc_pcm_queue_worker_request` | function | [include/flashvm/styxrpc_pcm_queue_worker.h:61](../include/flashvm/styxrpc_pcm_queue_worker.h#L61) |
<!-- source-links:end -->
