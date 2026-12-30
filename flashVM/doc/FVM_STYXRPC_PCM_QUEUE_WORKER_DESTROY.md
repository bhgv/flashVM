# fvm_styxrpc_pcm_queue_worker_destroy

[Русский](FVM_STYXRPC_PCM_QUEUE_WORKER_DESTROY.ru.md) · [API](STYX_RPC_PCM_QUEUE_WORKER.md)

```c
#include "flashvm/styxrpc_pcm_queue_worker.h"
void fvm_styxrpc_pcm_queue_worker_destroy(FVM_StyxPcmQueueWorker *worker);
```

Consume owned worker (NULL allowed). Stop and join before freeing mailbox; session must remain valid, no competing callers or further use. May wait; invoke after finished or session shutdown, not in AS execution.

Library: flashvm with OS ports and FVM_ENABLE_STYXRPC, matching hosted SDK. See the [wire test](../../disVM/native/media/tests/queue_worker.c).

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
