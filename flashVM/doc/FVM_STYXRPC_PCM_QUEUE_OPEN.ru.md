# fvm_styxrpc_pcm_queue_open

[English](FVM_STYXRPC_PCM_QUEUE_OPEN.md) · [API](STYX_RPC_PCM_QUEUE.ru.md)

```c
#include "flashvm/styxrpc_pcm_queue.h"
FVM_Result fvm_styxrpc_pcm_queue_open(struct StyxClient *session, const char *path,
    unsigned rate, unsigned channels, FVM_StyxPcmStop stop, void *state, FVM_StyxPcmQueue **out);
```

Открыть один уже выданный относительный путь в заимствованной подключённой session. Rate 8000–192000 Гц, channels 1 или 2. Необязательные stop(state) заимствованы до close. out получает собственный handle при [FVM_OK](../include/flashvm/flashvm.h#L44), иначе NULL. Неверные параметры, неподдерживаемое начальное состояние, отсутствие узла, нехватка памяти и I/O — существующие коды [FVM_Result](../include/flashvm/flashvm.h#L42). Несовпадение формата/протокола после открытия возвращает [FVM_ERROR](../include/flashvm/flashvm.h#L45) и закрывает. Устройство пустое на паузе. После начальной проверки stop открытие использует обычный таймаут RPC сессии. Если отмена совпала с открытием, worker завершает открытие и закрывает точный fid до завершения потока, без отдельной отложенной очистки; проверка снимка после открытия учитывает stop.

Библиотека: flashvm с FVM_ENABLE_STYXRPC и соответствующим hosted SDK. Вызовы могут ждать; сериализовать на одном I/O worker хоста. См. [исполняемый пример](../../disVM/native/media/tests/queue.c).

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
