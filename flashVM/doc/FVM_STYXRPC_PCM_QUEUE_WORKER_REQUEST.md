# fvm_styxrpc_pcm_queue_worker_request

[Русский](FVM_STYXRPC_PCM_QUEUE_WORKER_REQUEST.ru.md) · [API](STYX_RPC_PCM_QUEUE_WORKER.md)

```c
#include "flashvm/styxrpc_pcm_queue_worker.h"
FVM_Result fvm_styxrpc_pcm_queue_worker_request(FVM_StyxPcmQueueWorker *worker,
    FVM_StyxPcmQueueOp operation, const short *samples, size_t frames);
```

Borrow live worker. STATUS, PAUSE, RESUME, CLEAR require samples=NULL/frames=0; SEND copies frames×channels native signed 16-bit samples, at most 4096 bytes. OK means mailbox admission; NOT_FOUND means opening, occupied or stopped; ERROR means failed; INVALID_ARGUMENT means wrong inputs. Never waits for network. No new request until take.

Library: flashvm with OS ports and FVM_ENABLE_STYXRPC, matching hosted SDK. See the [wire test](../../disVM/native/media/tests/queue_worker.c).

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
