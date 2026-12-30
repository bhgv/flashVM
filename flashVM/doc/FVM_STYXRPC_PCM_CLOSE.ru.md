# fvm_styxrpc_pcm_close

[English](FVM_STYXRPC_PCM_CLOSE.md) · [API](STYX_RPC_PCM.ru.md)

Освободить собственный точный поток.

## Синтаксис

```c
#include "flashvm/styxrpc_pcm.h"

void fvm_styxrpc_pcm_close(FVM_StyxPcm *stream);
```

Библиотека: `flashvm` (`FVM_ENABLE_STYXRPC=ON`).

## Контракт

stream: handle во владении или NULL. Результата нет; clunk для живого fid, освобождение буфера/handle. Может ждать; сериализовать с передачами на I/O worker. Снять заимствованные callback вывода перед close; stop/state не освобождаются. Clunk не доказывает остановку физического устройства при разрыве.

Вызов заканчивает обычную ограниченную попытку clunk до возврата; отдельного отложенного cleanup клиента нет. Rclunk не доказывает завершение отложенного callback сервера. См. [завершение парного захвата](STYX_RPC_PLAYER_MICROPHONE.ru.md).

[Пример и ограничения платформ](STYX_RPC_PCM.ru.md) · [Исполняемый тест](../../disVM/native/media/TUTORIAL.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_StyxPcm` | struct | [src/styxrpc/pcm.c:18](../src/styxrpc/pcm.c#L18) |
| `fvm_styxrpc_pcm_close` | function | [include/flashvm/styxrpc_pcm.h:77](../include/flashvm/styxrpc_pcm.h#L77) |
<!-- source-links:end -->
