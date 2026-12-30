# fvm_styxrpc_pcm_queue_pause

[English](FVM_STYXRPC_PCM_QUEUE_PAUSE.md) · [API](STYX_RPC_PCM_QUEUE.ru.md)

```c
#include "flashvm/styxrpc_pcm_queue.h"
FVM_Result fvm_styxrpc_pcm_queue_pause(FVM_StyxPcmQueue *queue, int paused);
```

Заимствовать queue. Paused — 0 (пуск) либо 1 (пауза); успех подтверждает нужное состояние устройства. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном вводе, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) при прекращённом fid, [FVM_ERROR](../include/flashvm/flashvm.h#L45) прекращает fid при неопределённом или противоречивом состоянии. Накопленная очередь сохраняется.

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
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcmQueue` | struct | [src/styxrpc/pcm_queue.c:11](../src/styxrpc/pcm_queue.c#L11) |
| `fvm_styxrpc_pcm_queue_pause` | function | [include/flashvm/styxrpc_pcm_queue.h:45](../include/flashvm/styxrpc_pcm_queue.h#L45) |
<!-- source-links:end -->
