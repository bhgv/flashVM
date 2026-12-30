# fvm_styxrpc_pcm_queue_status

[English](FVM_STYXRPC_PCM_QUEUE_STATUS.md) · [API](STYX_RPC_PCM_QUEUE.ru.md)

```c
#include "flashvm/styxrpc_pcm_queue.h"
FVM_Result fvm_styxrpc_pcm_queue_status(FVM_StyxPcmQueue *queue, FVM_StyxPcmQueueInfo *out);
```

Заимствовать очередь и выходной буфер. [FVM_OK](../include/flashvm/flashvm.h#L44) заполняет rate, channels, capacity_frames, queued_frames и paused из одного проверенного снимка. Кадр — семпл каждого канала. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при NULL, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) при прекращённом fid, [FVM_ERROR](../include/flashvm/flashvm.h#L45) при ошибочном снимке с прекращением fid. При ошибке выход не меняется.

Библиотека: flashvm с FVM_ENABLE_STYXRPC и соответствующим hosted SDK. Вызовы могут ждать; сериализовать на одном I/O worker хоста. См. [исполняемый пример](../../disVM/native/media/tests/queue.c).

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
| `FVM_StyxPcmQueueInfo` | struct | [include/flashvm/styxrpc_pcm_queue.h:15](../include/flashvm/styxrpc_pcm_queue.h#L15) |
| `fvm_styxrpc_pcm_queue_status` | function | [include/flashvm/styxrpc_pcm_queue.h:33](../include/flashvm/styxrpc_pcm_queue.h#L33) |
<!-- source-links:end -->
