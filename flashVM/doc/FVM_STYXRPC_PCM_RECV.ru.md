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

stream: живой поток захвата; frames: 1–4096 кадров семплов; destination: выровненный native short-массив вызывающего; capacity_values: длина массива в значениях всех каналов (не менее frames*channels); out_frame: обязательный результат, обнуляется при отказе, при успехе заимствует destination. [FVM_OK](../include/flashvm/flashvm.h#L44) выдаёт аудиокадр точной геометрии без timestamp; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном вводе, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) после stop, [FVM_ERROR](../include/flashvm/flashvm.h#L45) при короткой/неудачной/отменённой передаче с прекращением fid. Не читать destination при отказе. Может ждать; сериализовать в I/O-потоке.

[Пример и ограничения платформ](STYX_RPC_PCM.ru.md) · [Исполняемый тест](../../disVM/native/media/TUTORIAL.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MediaFrame` | struct | [include/flashvm/multimedia.h:40](../include/flashvm/multimedia.h#L40) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcm` | struct | [src/styxrpc/pcm.c:18](../src/styxrpc/pcm.c#L18) |
| `fvm_styxrpc_pcm_recv` | function | [include/flashvm/styxrpc_pcm.h:44](../include/flashvm/styxrpc_pcm.h#L44) |
<!-- source-links:end -->
