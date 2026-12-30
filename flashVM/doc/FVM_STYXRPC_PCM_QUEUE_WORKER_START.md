# fvm_styxrpc_pcm_queue_worker_start

[Русский](FVM_STYXRPC_PCM_QUEUE_WORKER_START.ru.md) · [API](STYX_RPC_PCM_QUEUE_WORKER.md)

```c
#include "flashvm/styxrpc_pcm_queue_worker.h"
FVM_Result fvm_styxrpc_pcm_queue_worker_start(struct StyxClient *session, const char *path,
    unsigned rate, unsigned channels, FVM_StyxPcmQueueWorker **out);
```

Borrow attached session until destroy; copy selected relative path (max 1024 bytes), rate 8000–192000 Hz and 1/2 channels. On [FVM_OK](../include/flashvm/flashvm.h#L44) out owns a worker in its opening lifecycle, not necessarily a device. Failure sets out NULL and returns INVALID_ARGUMENT, OUT_OF_MEMORY or ERROR. No remote wait. One native worker only.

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
| `fvm_styxrpc_pcm_queue_worker_start` | function | [include/flashvm/styxrpc_pcm_queue_worker.h:50](../include/flashvm/styxrpc_pcm_queue_worker.h#L50) |
<!-- source-links:end -->
