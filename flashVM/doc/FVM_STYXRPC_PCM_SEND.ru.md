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

stream: живой поток вывода; frame: заимствованный непрерывный знаковый 16-bit native PCM с чередованием каналов, samples 1–4096 кадров, rate/channels точной геометрии открытия, size=samples*channels*2, width/height/stride ноль. Преобразует в S16LE. [FVM_OK](../include/flashvm/flashvm.h#L44) — байты подтверждены, не обязательно проиграны. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверной геометрии, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) после stop, [FVM_ERROR](../include/flashvm/flashvm.h#L45) при короткой/неудачной/отменённой передаче; прекращение fid без повтора. Может ждать, сериализовать в I/O-потоке.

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
| `fvm_styxrpc_pcm_send` | function | [include/flashvm/styxrpc_pcm.h:59](../include/flashvm/styxrpc_pcm.h#L59) |
<!-- source-links:end -->
