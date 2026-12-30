# fvm_styxrpc_pcm_output

[English](FVM_STYXRPC_PCM_OUTPUT.md) · [API](STYX_RPC_PCM.ru.md)

Выдать существующие callback вывода мультимедиа.

## Синтаксис

```c
#include "flashvm/styxrpc_pcm.h"

FVM_Result fvm_styxrpc_pcm_output(FVM_StyxPcm *stream, FVM_MediaOutput *out);
```

Библиотека: `flashvm` (`FVM_ENABLE_STYXRPC=ON`).

## Контракт

stream: живой поток вывода, заимствован на время жизни таблицы; out: обязательный результат, обнуляется при ошибке. FVM_OK устанавливает write (как send) и stop (идемпотентный close fid, не доказательство эффекта при разрыве); FVM_INVALID_ARGUMENT при неверном потоке/результате, FVM_NOT_FOUND после прекращения. Публикация без I/O. Callback только в I/O-потоке, сериализованно; снять перед закрытием потока. Stop разрушительный, без переоткрытия.

[Пример и ограничения платформ](STYX_RPC_PCM.ru.md) · [Исполняемый тест](../../disVM/native/media/TUTORIAL.ru.md)
