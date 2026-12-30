# fvm_styxrpc_pcm_async_status

[English](FVM_STYXRPC_PCM_ASYNC_STATUS.md) · [API](STYX_RPC_PCM_ASYNC.ru.md)

## Синтаксис

```c
#include "flashvm/styxrpc_pcm_async.h"

FVM_Result fvm_styxrpc_pcm_async_status(FVM_StyxPcmAsync *queue,
    FVM_StyxPcmAsyncStatus *out);
```

Библиотека: `flashvm` (включены OS ports, `FVM_ENABLE_STYXRPC=ON` и совместимый SDK).

## Контракт

Скопировать синхронизированный снимок жизненного цикла/транспорта без I/O.

- `queue`: живая ненулевая очередь.
- `out`: ненулевая память вызывающего.
- [FVM_OK](../include/flashvm/flashvm.h#L44) заполняет поля; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) не меняет out.

State: OPENING (не проверено), READY (можно принять блок), STOPPING (отмена), STOPPED (отмена завершена), FAILED (зафиксированный отказ). pending_frames — принятые кадры семплов, ожидающие полного подтверждения записи, включая текущий блок; ноль после прекращения. Не учитывает буфер удалённого драйвера, не является проигранной позицией. finished становится ненулевым после освобождения fid, когда можно выполнить join. Только короткий mutex, без выделения памяти и сетевого ожидания. Снимок может немедленно устареть.

Пример: в следующем такте владельца `fvm_styxrpc_pcm_async_status(queue, &status)`, проверить READY перед отправкой, FAILED для отчёта/прекращения, finished перед destroy.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcmAsync` | struct | [src/styxrpc/pcm_async.c:28](../src/styxrpc/pcm_async.c#L28) |
| `FVM_StyxPcmAsyncStatus` | struct | [include/flashvm/styxrpc_pcm_async.h:33](../include/flashvm/styxrpc_pcm_async.h#L33) |
| `fvm_styxrpc_pcm_async_status` | function | [include/flashvm/styxrpc_pcm_async.h:67](../include/flashvm/styxrpc_pcm_async.h#L67) |
<!-- source-links:end -->
