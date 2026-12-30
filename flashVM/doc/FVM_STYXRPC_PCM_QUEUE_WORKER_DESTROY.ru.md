# fvm_styxrpc_pcm_queue_worker_destroy

[English](FVM_STYXRPC_PCM_QUEUE_WORKER_DESTROY.md) · [API](STYX_RPC_PCM_QUEUE_WORKER.ru.md)

```c
#include "flashvm/styxrpc_pcm_queue_worker.h"
void fvm_styxrpc_pcm_queue_worker_destroy(FVM_StyxPcmQueueWorker *worker);
```

Освободить собственный worker (NULL допустим). Stop и join до освобождения mailbox; session жива, нет конкурирующих вызовов и дальнейшего использования. Может ждать; вызывать после finished либо остановки session, не из выполнения AS.

Библиотека: flashvm с OS ports и FVM_ENABLE_STYXRPC, соответствующий hosted SDK. См. [wire-тест](../../disVM/native/media/tests/queue_worker.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_StyxPcmQueueWorker` | struct | [src/styxrpc/pcm_queue_worker.c:18](../src/styxrpc/pcm_queue_worker.c#L18) |
| `fvm_styxrpc_pcm_queue_worker_destroy` | function | [include/flashvm/styxrpc_pcm_queue_worker.h:88](../include/flashvm/styxrpc_pcm_queue_worker.h#L88) |
<!-- source-links:end -->
