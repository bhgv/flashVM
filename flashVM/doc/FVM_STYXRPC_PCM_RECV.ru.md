# fvm_styxrpc_pcm_recv

[English](FVM_STYXRPC_PCM_RECV.md) · [API](STYX_RPC_PCM.ru.md)

Захватить ограниченный native PCM-кадр.

## Синтаксис

```c
#include "flashvm/styxrpc_pcm.h"

FVM_Result fvm_styxrpc_pcm_recv(FVM_StyxPcm *stream, size_t frames, short *destination,
    size_t capacity_values, FVM_MediaFrame *out_frame);
```

Библиотека: `flashvm` (`FVM_ENABLE_STYXRPC=ON`).

## Контракт

stream: живой поток захвата; frames: 1–4096 кадров семплов; destination: выровненный native short-массив вызывающего; capacity_values: длина массива в значениях всех каналов (не менее frames*channels); out_frame: обязательный результат, обнуляется при отказе, при успехе заимствует destination. FVM_OK выдаёт аудиокадр точной геометрии без timestamp; FVM_INVALID_ARGUMENT при неверном вводе, FVM_NOT_FOUND после stop, FVM_ERROR при короткой/неудачной/отменённой передаче с прекращением fid. Не читать destination при отказе. Может ждать; сериализовать в I/O-потоке.

[Пример и ограничения платформ](STYX_RPC_PCM.ru.md) · [Исполняемый тест](../../disVM/native/media/TUTORIAL.ru.md)
