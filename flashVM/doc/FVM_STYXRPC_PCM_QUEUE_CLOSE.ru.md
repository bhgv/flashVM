# fvm_styxrpc_pcm_queue_close

[English](FVM_STYXRPC_PCM_QUEUE_CLOSE.md) · [API](STYX_RPC_PCM_QUEUE.ru.md)

```c
#include "flashvm/styxrpc_pcm_queue.h"
void fvm_styxrpc_pcm_queue_close(FVM_StyxPcmQueue *queue);
```

Освободить собственную queue, NULL допустим. Обычная ограниченная по времени попытка clunk точного fid на I/O worker даже после отмены; отбросить накопленные и нативные байты без drain. Исправный транспорт подтверждает clunk до возврата; при отказе транспорта подтверждение не гарантируется. Результата нет; handle далее не использовать. Заимствованное состояние отмены должно жить во время close.

Библиотека: flashvm с FVM_ENABLE_STYXRPC и соответствующим hosted SDK. Вызовы могут ждать; сериализовать на одном I/O worker хоста. См. [исполняемый пример](../../disVM/native/media/tests/queue.c).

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
