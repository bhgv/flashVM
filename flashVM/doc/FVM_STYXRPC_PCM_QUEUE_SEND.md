# fvm_styxrpc_pcm_queue_send

[Русский](FVM_STYXRPC_PCM_QUEUE_SEND.ru.md) · [API](STYX_RPC_PCM_QUEUE.md)

```c
#include "flashvm/styxrpc_pcm_queue.h"
FVM_Result fvm_styxrpc_pcm_queue_send(FVM_StyxPcmQueue *queue, const short *samples, size_t frames);
```

Borrow a live queue and buffer of frames × channels native signed 16-bit values for this call. Frames must be nonzero and at most 4096/(2×channels). [FVM_OK](../include/flashvm/flashvm.h#L44) confirms submission to FIFO, not playback. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid inputs. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for insufficient space (no staging) or retired fid. [FVM_ERROR](../include/flashvm/flashvm.h#L45) retires on malformed/failed/uncertain I/O; no retry or promise of no physical effect.

Library: flashvm with FVM_ENABLE_STYXRPC and matching hosted SDK. All calls may wait; serialize on one host I/O worker. See the [executable example](../../disVM/native/media/tests/queue.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcmQueue` | struct | [src/styxrpc/pcm_queue.c:11](../src/styxrpc/pcm_queue.c#L11) |
| `fvm_styxrpc_pcm_queue_send` | function | [include/flashvm/styxrpc_pcm_queue.h:41](../include/flashvm/styxrpc_pcm_queue.h#L41) |
<!-- source-links:end -->
