# fvm_styxrpc_pcm_send

[Русский](FVM_STYXRPC_PCM_SEND.ru.md) · [API](STYX_RPC_PCM.md)

Submit an exact native PCM frame.

## Syntax

```c
#include "flashvm/styxrpc_pcm.h"

FVM_Result fvm_styxrpc_pcm_send(FVM_StyxPcm *stream, const FVM_MediaFrame *frame);
```

Library: `flashvm` (`FVM_ENABLE_STYXRPC=ON`).

## Contract

stream: live playback stream; frame: borrowed contiguous native signed-16-bit interleaved audio, samples 1–4096 frames, channels/rate exactly opened geometry, size=samples*channels*2, width/height/stride zero. Converts to S16LE. [FVM_OK](../include/flashvm/flashvm.h#L44) means bytes acknowledged, not audible or drained. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for geometry, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) after stop, [FVM_ERROR](../include/flashvm/flashvm.h#L45) on failure/short/cancel; retire fid without replay. May wait; serialize on I/O worker.

[Example and platform constraints](STYX_RPC_PCM.md) · [Executable test](../../disVM/native/media/TUTORIAL.md)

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
| `fvm_styxrpc_pcm_send` | function | [include/flashvm/styxrpc_pcm.h:54](../include/flashvm/styxrpc_pcm.h#L54) |
<!-- source-links:end -->
