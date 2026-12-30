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

FVM_OK означает запуск потока, а не открытие ресурса. Начальное состояние OPENING; поток проверяет фактический формат и открывает только вывод. FVM_INVALID_ARGUMENT — отсутствие/неверные параметры; FVM_OUT_OF_MEMORY — нехватка памяти; FVM_ERROR — ошибка инициализации синхронизации/потока. Без сетевого I/O вызывающего, возможны выделение памяти и создание потока. Ошибка открытия проявляется асинхронно как FAILED в статусе. Освободить после снятия callback и до освобождения сессии.

Пример: `fvm_styxrpc_pcm_async_start(session, data, ctl, 48000, 2, &queue)` при точном формате маунта.
