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

[FVM_OK](../include/flashvm/flashvm.h#L44) задаёт struct_size, userdata, write и stop (контракт кадров только аудио). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47), если любой аргумент NULL. Без транспортного I/O. Снять все копии до destroy.

`write(userdata, frame)`: точный native-endian S16 audio, 1–1024 кадра семплов, частота/каналы как при start, правильное число байтов, без геометрии видео. [FVM_OK](../include/flashvm/flashvm.h#L44) целиком копирует блок (буфер можно менять после возврата); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном формате; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) при открытии/заполнении/остановке (байты не приняты); [FVM_ERROR](../include/flashvm/flashvm.h#L45) после терминальной ошибки. Метка времени не передаётся. Восемь блоков с учётом текущего; это не физическая очередь вывода.

`stop(userdata)`: идемпотентный [FVM_OK](../include/flashvm/flashvm.h#L44), отменяет транспорт, очищает ожидающие блоки, не ждёт завершения/подтверждения физического воспроизведения, сохраняет терминальную ошибку. Не возобновляет и не переоткрывает. Не вызывать callback после destroy.

Пример: `output.write(output.userdata, &frame)` после READY; сохранить непринятый блок только при открытии/заполнении, проверить статус.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MediaOutput` | struct | [include/flashvm/multimedia.h:80](../include/flashvm/multimedia.h#L80) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcmAsync` | struct | [src/styxrpc/pcm_async.c:28](../src/styxrpc/pcm_async.c#L28) |
| `fvm_styxrpc_pcm_async_output` | function | [include/flashvm/styxrpc_pcm_async.h:60](../include/flashvm/styxrpc_pcm_async.h#L60) |
<!-- source-links:end -->
