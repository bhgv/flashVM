# fvm_styxrpc_pcm_queue_worker_stop

[English](FVM_STYXRPC_PCM_QUEUE_WORKER_STOP.md) · [API](STYX_RPC_PCM_QUEUE_WORKER.ru.md)

```c
#include "flashvm/styxrpc_pcm_queue_worker.h"
FVM_Result fvm_styxrpc_pcm_queue_worker_stop(FVM_StyxPcmQueueWorker *worker);
```

Заимствовать worker. Запросить отмену, сделать снимок невалидным, сбросить неполученный результат, разбудить поток. OK даже после остановки/ошибки; NULL — INVALID_ARGUMENT. Терминальная ошибка сохраняется. Не ждёт clunk и не отменяет возможный уже случившийся эффект. Worker остаётся завершающимся до конца ограниченной RPC-попытки открытия/закрытия; не открывать следующую эксклюзивную очередь до finished.

Библиотека: flashvm с OS ports и FVM_ENABLE_STYXRPC, соответствующий hosted SDK. См. [wire-тест](../../disVM/native/media/tests/queue_worker.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcmQueueWorker` | struct | [src/styxrpc/pcm_queue_worker.c:18](../src/styxrpc/pcm_queue_worker.c#L18) |
| `fvm_styxrpc_pcm_queue_worker_stop` | function | [include/flashvm/styxrpc_pcm_queue_worker.h:82](../include/flashvm/styxrpc_pcm_queue_worker.h#L82) |
<!-- source-links:end -->
