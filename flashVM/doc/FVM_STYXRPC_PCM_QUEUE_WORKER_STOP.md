# fvm_styxrpc_pcm_queue_worker_stop

[Русский](FVM_STYXRPC_PCM_QUEUE_WORKER_STOP.ru.md) · [API](STYX_RPC_PCM_QUEUE_WORKER.md)

```c
#include "flashvm/styxrpc_pcm_queue_worker.h"
FVM_Result fvm_styxrpc_pcm_queue_worker_stop(FVM_StyxPcmQueueWorker *worker);
```

Borrow worker. Request cancellation, invalidate status and discard unconsumed completion, wake worker. OK even if already stopped or failed; NULL returns INVALID_ARGUMENT. Sticky failure remains visible. Does not wait for clunk or retract a possibly committed device effect. The worker remains retiring through the bounded open/close RPC attempt; do not start a replacement exclusive queue until finished.

Library: flashvm with OS ports and FVM_ENABLE_STYXRPC, matching hosted SDK. See the [wire test](../../disVM/native/media/tests/queue_worker.c).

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
