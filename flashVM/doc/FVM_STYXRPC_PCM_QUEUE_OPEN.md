# fvm_styxrpc_pcm_queue_open

[Русский](FVM_STYXRPC_PCM_QUEUE_OPEN.ru.md) · [API](STYX_RPC_PCM_QUEUE.md)

```c
#include "flashvm/styxrpc_pcm_queue.h"
FVM_Result fvm_styxrpc_pcm_queue_open(struct StyxClient *session, const char *path,
    unsigned rate, unsigned channels, FVM_StyxPcmStop stop, void *state, FVM_StyxPcmQueue **out);
```

Open a single already authorized relative path on the borrowed attached session. Rate 8000–192000 Hz; channels 1 or 2. Optional stop(state) borrowed until close. out receives an owned handle on [FVM_OK](../include/flashvm/flashvm.h#L44); otherwise NULL. Invalid arguments, unsupported initial state, missing node, memory or I/O error are distinguished by existing [FVM_Result](../include/flashvm/flashvm.h#L42) codes. Format or protocol mismatch after opening returns [FVM_ERROR](../include/flashvm/flashvm.h#L45) and closes. Device starts paused and empty. The open itself uses the session’s ordinary RPC deadline after the initial stop check. If cancellation races an admitted open, the worker finishes the open and closes its exact fid before retirement rather than scheduling an independent deferred cleanup; the post-open snapshot still observes stop.

Library: flashvm with FVM_ENABLE_STYXRPC and matching hosted SDK. All calls may wait; serialize on one host I/O worker. See the [executable example](../../disVM/native/media/tests/queue.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcmQueue` | struct | [src/styxrpc/pcm_queue.c:11](../src/styxrpc/pcm_queue.c#L11) |
| `FVM_StyxPcmStop` | callback typedef | [include/flashvm/styxrpc_pcm.h:20](../include/flashvm/styxrpc_pcm.h#L20) |
| `fvm_styxrpc_pcm_queue_open` | function | [include/flashvm/styxrpc_pcm_queue.h:28](../include/flashvm/styxrpc_pcm_queue.h#L28) |
<!-- source-links:end -->
