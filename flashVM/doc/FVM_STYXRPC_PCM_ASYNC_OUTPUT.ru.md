# fvm_styxrpc_pcm_async_output

[English](FVM_STYXRPC_PCM_ASYNC_OUTPUT.md) · [API](STYX_RPC_PCM_ASYNC.ru.md)

## Синтаксис

```c
#include "flashvm/styxrpc_pcm_async.h"

FVM_Result fvm_styxrpc_pcm_async_output(FVM_StyxPcmAsync *queue,
    FVM_MediaOutput *out);
```

Библиотека: `flashvm` (включены OS ports, `FVM_ENABLE_STYXRPC=ON` и совместимый SDK).

## Контракт

Выдать существующую таблицу вывода хоста, заимствующую живую очередь.

- `queue`: ненулевая собственная очередь, возможно ещё открывается.
- `out`: обязательная таблица, очищается до проверки.

FVM_OK задаёт struct_size, userdata, write и stop (контракт кадров только аудио). FVM_INVALID_ARGUMENT, если любой аргумент NULL. Без транспортного I/O. Снять все копии до destroy.

`write(userdata, frame)`: точный native-endian S16 audio, 1–1024 кадра семплов, частота/каналы как при start, правильное число байтов, без геометрии видео. FVM_OK целиком копирует блок (буфер можно менять после возврата); FVM_INVALID_ARGUMENT при неверном формате; FVM_NOT_FOUND при открытии/заполнении/остановке (байты не приняты); FVM_ERROR после терминальной ошибки. Метка времени не передаётся. Восемь блоков с учётом текущего; это не физическая очередь вывода.

`stop(userdata)`: идемпотентный FVM_OK, отменяет транспорт, очищает ожидающие блоки, не ждёт завершения/подтверждения физического воспроизведения, сохраняет терминальную ошибку. Не возобновляет и не переоткрывает. Не вызывать callback после destroy.

Пример: `output.write(output.userdata, &frame)` после READY; сохранить непринятый блок только при открытии/заполнении, проверить статус.
