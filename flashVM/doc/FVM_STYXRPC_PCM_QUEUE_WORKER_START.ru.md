# fvm_styxrpc_pcm_queue_worker_start

[English](FVM_STYXRPC_PCM_QUEUE_WORKER_START.md) · [API](STYX_RPC_PCM_QUEUE_WORKER.ru.md)

```c
#include "flashvm/styxrpc_pcm_queue_worker.h"
FVM_Result fvm_styxrpc_pcm_queue_worker_start(struct StyxClient *session, const char *path,
    unsigned rate, unsigned channels, FVM_StyxPcmQueueWorker **out);
```

Заимствовать session до destroy; копировать выбранный относительный путь (до 1024 байт), rate 8000–192000 Гц и channels 1/2. [FVM_OK](../include/flashvm/flashvm.h#L44) выдаёт собственный worker в цикле открытия, не обязательно устройство. При ошибке out=NULL, INVALID_ARGUMENT, OUT_OF_MEMORY или ERROR. Без ожидания сети. Один нативный worker.

Библиотека: flashvm с OS ports и FVM_ENABLE_STYXRPC, соответствующий hosted SDK. См. [wire-тест](../../disVM/native/media/tests/queue_worker.c).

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
| `fvm_styxrpc_pcm_queue_worker_start` | function | [include/flashvm/styxrpc_pcm_queue_worker.h:50](../include/flashvm/styxrpc_pcm_queue_worker.h#L50) |
<!-- source-links:end -->
