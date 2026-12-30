# fvm_styxrpc_pcm_open

[English](FVM_STYXRPC_PCM_OPEN.md) · [API](STYX_RPC_PCM.ru.md)

Открыть точный выданный путь PCM.

## Синтаксис

```c
#include "flashvm/styxrpc_pcm.h"

FVM_Result fvm_styxrpc_pcm_open(struct StyxClient *session, const char *data,
    const char *control, unsigned direction, unsigned rate, unsigned channels,
    FVM_StyxPcmStop stop, void *state, FVM_StyxPcm **out);
```

Библиотека: `flashvm` (`FVM_ENABLE_STYXRPC=ON`).

## Контракт

session: подключённый выбранный DisVM клиент, заимствован на open; data/control: разные непустые относительные пути, заимствованы на open; direction: FVM_STYX_PCM_CAPTURE или FVM_STYX_PCM_PLAYBACK; rate: 8000–192000 Гц, channels: 1 или 2. stop/state: необязательные заимствованные callback/аргумент до close; out: ненулевой указатель, обнуляется при допуске. FVM_OK передаёт владение потоком; точный fid удерживает клиента. FVM_INVALID_ARGUMENT при неверном вводе, FVM_UNSUPPORTED при несовпадении control/формата, FVM_NOT_FOUND или FVM_ERROR при отказе/сбое/отмене, FVM_OUT_OF_MEMORY при нехватке памяти. Без умолчания/fallback. Может ждать, вызывать в I/O-потоке.

[Пример и ограничения платформ](STYX_RPC_PCM.ru.md) · [Исполняемый тест](../../disVM/native/media/TUTORIAL.ru.md)
