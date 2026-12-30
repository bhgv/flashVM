# fvm_styxrpc_pcm_queue_close

[Русский](FVM_STYXRPC_PCM_QUEUE_CLOSE.ru.md) · [API](STYX_RPC_PCM_QUEUE.md)

```c
#include "flashvm/styxrpc_pcm_queue.h"
void fvm_styxrpc_pcm_queue_close(FVM_StyxPcmQueue *queue);
```

Consume the owned queue, NULL allowed. Perform the exact fid’s ordinary bounded clunk attempt on the I/O worker even after cancellation; discard remaining staged/native queued bytes without draining. A healthy transport acknowledges clunk before return; no acknowledgement is guaranteed on a broken transport. No result or further use of handle. Borrowed cancellation state must remain valid during close.

Library: flashvm with FVM_ENABLE_STYXRPC and matching hosted SDK. All calls may wait; serialize on one host I/O worker. See the [executable example](../../disVM/native/media/tests/queue.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_StyxPcmQueue` | struct | [src/styxrpc/pcm_queue.c:11](../src/styxrpc/pcm_queue.c#L11) |
| `fvm_styxrpc_pcm_queue_close` | function | [include/flashvm/styxrpc_pcm_queue.h:50](../include/flashvm/styxrpc_pcm_queue.h#L50) |
<!-- source-links:end -->
