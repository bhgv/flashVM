# fvm_styxrpc_pcm_send

[English](FVM_STYXRPC_PCM_SEND.md) · [API](STYX_RPC_PCM.ru.md)

Передать точный native PCM-кадр.

## Синтаксис

```c
#include "flashvm/styxrpc_pcm.h"

FVM_Result fvm_styxrpc_pcm_send(FVM_StyxPcm *stream, const FVM_MediaFrame *frame);
```

Библиотека: `flashvm` (`FVM_ENABLE_STYXRPC=ON`).

## Контракт

stream: живой поток вывода; frame: заимствованный непрерывный знаковый 16-bit native PCM с чередованием каналов, samples 1–4096 кадров, rate/channels точной геометрии открытия, size=samples*channels*2, width/height/stride ноль. Преобразует в S16LE. FVM_OK — байты подтверждены, не обязательно проиграны. FVM_INVALID_ARGUMENT при неверной геометрии, FVM_NOT_FOUND после stop, FVM_ERROR при короткой/неудачной/отменённой передаче; прекращение fid без повтора. Может ждать, сериализовать в I/O-потоке.

[Пример и ограничения платформ](STYX_RPC_PCM.ru.md) · [Исполняемый тест](../../disVM/native/media/TUTORIAL.ru.md)
