# fvm_styxrpc_pcm_async_start

[English](FVM_STYXRPC_PCM_ASYNC_START.md) · [API](STYX_RPC_PCM_ASYNC.ru.md)

## Синтаксис

```c
#include "flashvm/styxrpc_pcm_async.h"

FVM_Result fvm_styxrpc_pcm_async_start(struct StyxClient *session,
    const char *data, const char *control, unsigned rate, unsigned channels,
    FVM_StyxPcmAsync **out);
```

Библиотека: `flashvm` (включены OS ports, `FVM_ENABLE_STYXRPC=ON` и совместимый SDK).

## Контракт

Запустить асинхронный поток записи для явного ресурса DisVM/VFS.

- `session`: ненулевая подключённая сессия, заимствована до destroy.
- `data`, `control`: различные непустые относительные пути в сессии. Копируются до возврата; нет путей по умолчанию или обхода.
- `rate`: точная частота источника/вывода в Гц (8000–192000).
- `channels`: 1 или 2.
- `out`: обязательный, получает собственную очередь при успехе и NULL иначе.

[FVM_OK](../include/flashvm/flashvm.h#L44) означает запуск потока, а не открытие ресурса. Начальное состояние OPENING; поток проверяет фактический формат и открывает только вывод. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — отсутствие/неверные параметры; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — нехватка памяти; [FVM_ERROR](../include/flashvm/flashvm.h#L45) — ошибка инициализации синхронизации/потока. Без сетевого I/O вызывающего, возможны выделение памяти и создание потока. Ошибка открытия проявляется асинхронно как FAILED в статусе. Освободить после снятия callback и до освобождения сессии.

Пример: `fvm_styxrpc_pcm_async_start(session, data, ctl, 48000, 2, &queue)` при точном формате маунта.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcmAsync` | struct | [src/styxrpc/pcm_async.c:28](../src/styxrpc/pcm_async.c#L28) |
| `fvm_styxrpc_pcm_async_start` | function | [include/flashvm/styxrpc_pcm_async.h:47](../include/flashvm/styxrpc_pcm_async.h#L47) |
<!-- source-links:end -->
