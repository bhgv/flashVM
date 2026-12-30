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
- FVM_OK заполняет поля; FVM_INVALID_ARGUMENT не меняет out.

State: OPENING (не проверено), READY (можно принять блок), STOPPING (отмена), STOPPED (отмена завершена), FAILED (зафиксированный отказ). pending_frames — принятые кадры семплов, ожидающие полного подтверждения записи, включая текущий блок; ноль после прекращения. Не учитывает буфер удалённого драйвера, не является проигранной позицией. finished становится ненулевым после освобождения fid, когда можно выполнить join. Только короткий mutex, без выделения памяти и сетевого ожидания. Снимок может немедленно устареть.

Пример: в следующем такте владельца `fvm_styxrpc_pcm_async_status(queue, &status)`, проверить READY перед отправкой, FAILED для отчёта/прекращения, finished перед destroy.
